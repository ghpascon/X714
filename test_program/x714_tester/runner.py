"""Motor de execução: mostra o que é enviado, o que chegou e valida contra o esperado."""

from __future__ import annotations

import fnmatch
import json
import re
import time
from datetime import datetime
from pathlib import Path
from typing import Optional

import questionary
import serial
from rich import box
from rich.console import Console
from rich.markup import escape
from rich.panel import Panel
from rich.table import Table

from .link import TAG_STREAM_RE, SerialLink, TagInfo, parse_tags_line
from .model import Case, CaseResult, Param, Step, StepResult

GRACE = 0.3  # tempo extra depois que todas as respostas esperadas chegaram
PLACEHOLDER = re.compile(r"<([a-z_0-9]+(?::[a-z_0-9]+)?)>")
SETUP_CMDS = ("#rf_mode:", "#write_retry:", "#write_power:", "#ant_check:", "#setup_reader")
ERR_RE = re.compile(r"ERROR|INVALID_CMD|TIMEOUT|FAIL", re.I)
OK_RE = re.compile(r":OK\b|^#PONG|SETUP_DONE|ENABLED|^#READING|^#IDLE", re.I)


class UserAbort(Exception):
    """Usuário pediu para voltar ao menu (ou pressionou Ctrl+C num prompt)."""


class Tester:
    def __init__(self, link: SerialLink, console: Console, report_dir: Path):
        self.link = link
        self.con = console
        self.report_dir = report_dir
        self.cfg: dict[str, str] = {}
        self.dynamic: dict[str, list[str]] = {}
        self.rf_mode_desc: dict[str, str] = {}
        self.vars: dict[str, str] = {}
        self.tag: Optional[TagInfo] = None
        self.filter_mode = "epc"  # filtro usado nas operações de tag: epc ou tid
        self.auto = False  # executa sem perguntar (testes perigosos são pulados)
        self.verbose = True  # mostra todas as linhas recebidas (inclusive #T+ e passos silenciosos)
        self.results: list[CaseResult] = []

    # ------------------------------------------------------------------ prompts
    @staticmethod
    def _ask(question):
        answer = question.ask()
        if answer is None:
            raise UserAbort()
        return answer

    def ask_select(self, message: str, choices: list) -> str:
        return self._ask(questionary.select(message, choices=choices))

    def ask_text(self, message: str, default: str = "") -> str:
        return self._ask(questionary.text(message, default=default))

    def ask_confirm(self, message: str, default: bool = True) -> bool:
        return self._ask(questionary.confirm(message, default=default))

    # ------------------------------------------------------------------ placeholders
    def lookup(self, key: str, params: dict[str, str]) -> Optional[str]:
        if key in params:
            return params[key]
        if key in self.vars:
            return self.vars[key]
        if key.startswith("cfg:"):
            return self.cfg.get(key[4:])
        tag = self.tag
        if tag is None:
            return None
        epc = tag.epc
        use_tid = self.filter_mode == "tid" and bool(tag.tid)
        table = {
            "epc": epc,
            "tid": tag.tid or None,
            "tag_type": "tid" if use_tid else "epc",
            "tag_value": tag.tid if use_tid else epc,
            "epc_prefix": epc[:4],
            "epc_other": epc[:-4] + ("1234" if epc[-4:].upper() == "ABCD" else "ABCD"),
        }
        return table.get(key)

    def subst(self, text: str, params: dict[str, str], regex: bool = False) -> str:
        def repl(match: re.Match) -> str:
            value = self.lookup(match.group(1), params)
            if value is None:
                return match.group(0)
            return re.escape(value) if regex else value

        return PLACEHOLDER.sub(repl, text)

    @staticmethod
    def unresolved(text: str) -> bool:
        return bool(PLACEHOLDER.search(text))

    # ------------------------------------------------------------------ envio/recebimento
    def _style(self, text: str) -> str:
        if not text.startswith("#"):
            return "grey50"
        if ERR_RE.search(text):
            return "red"
        if OK_RE.search(text):
            return "green"
        return "cyan"

    def run_step(self, step: Step, params: dict[str, str], quiet: Optional[bool] = None) -> StepResult:
        quiet = (step.quiet if quiet is None else quiet) and not self.verbose
        cmd = self.subst(step.cmd, params)
        expects = [(e, self.subst(e.pattern, params, regex=True)) for e in step.expect]
        required = [pat for e, pat in expects if not e.absent]

        mark = self.link.mark()
        t0 = time.time()
        self.con.print(f"[bold blue]TX →[/] [bold]{escape(cmd)}[/]")
        try:
            self.link.send(cmd)
        except serial.SerialException as exc:
            self.con.print(f"[red]erro de envio: {escape(str(exc))}[/]")
            return StepResult(cmd, False, [], [f"erro de envio: {exc}"])

        printed = 0
        tag_events = 0
        satisfied_at: Optional[float] = None
        min_end = t0 + step.collect
        hard_end = t0 + max(step.timeout, step.collect)

        while True:
            now = time.time()
            new_lines = self.link.lines_after(mark + printed)
            for line in new_lines:
                if line.text.startswith("#T+"):
                    tag_events += 1
                    if quiet or (tag_events > 3 and not self.verbose):
                        continue
                elif quiet:
                    continue
                self.con.print(
                    f"[bold magenta]RX ←[/] [grey50]+{line.ts - t0:5.2f}s[/] "
                    f"[{self._style(line.text)}]{escape(line.text)}[/]"
                )
            printed += len(new_lines)

            texts = [ln.text for ln in self.link.lines_after(mark)]
            satisfied = all(any(re.search(p, t, re.I) for t in texts) for p in required)
            if satisfied and satisfied_at is None:
                satisfied_at = now
            if satisfied_at is not None and now >= satisfied_at + GRACE and now >= min_end:
                break
            if now >= hard_end:
                break
            time.sleep(0.03)

        texts = [ln.text for ln in self.link.lines_after(mark)]
        extra = ""
        if tag_events > 3 and not quiet and not self.verbose:
            extra = f" (mostrando 3 de {tag_events} eventos de tag)"
        if quiet or extra:
            visible = len([t for t in texts if not t.startswith("#T+")])
            self.con.print(f"[grey50]    ... {visible} linhas recebidas, {tag_events} eventos #T+{extra}[/]")
        if not texts and (expects or step.check):
            self.con.print("[yellow]    (nenhuma resposta recebida)[/]")

        restart_ok = True
        if step.action == "restart":
            restart_ok = self._wait_restart()

        ok, notes = self._evaluate(step, expects, texts)
        if not restart_ok:
            ok = False
            notes.append("módulo não voltou a responder #ping após o restart")
        for var, pattern in step.capture.items():
            for text in texts:
                match = re.search(pattern, text, re.I)
                if match:
                    self.vars[var] = match.group(1)
                    self.con.print(f"[grey50]    captura {var} = {escape(match.group(1))}[/]")
                    break
        if step.cmd.lower().startswith(SETUP_CMDS) and not any("SETUP_DONE" in t.upper() for t in texts) and not any(t.upper().startswith("#ERROR") for t in texts):
            self._wait_setup_done()
        return StepResult(cmd, ok, texts, notes)

    def _evaluate(self, step: Step, expects, texts: list[str]) -> tuple[bool, list[str]]:
        ok = True
        notes: list[str] = []
        for expect, pattern in expects:
            found = any(re.search(pattern, t, re.I) for t in texts)
            good = (not found) if expect.absent else found
            label = expect.desc or pattern
            prefix = "não deve conter" if expect.absent else "esperado"
            if good:
                self.con.print(f"  [green]✓[/] {prefix}: [grey70]{escape(label)}[/]")
            else:
                ok = False
                self.con.print(f"  [red]✗[/] {prefix}: [grey70]{escape(label)}[/]")
                notes.append(f"{prefix}: {label}")
        if step.check:
            try:
                good, message = step.check(texts, self)
            except Exception as exc:  # noqa: BLE001 - check do usuário não deve derrubar o runner
                good, message = False, f"erro no check: {exc}"
            self.con.print(f"  [{'green' if good else 'red'}]{'✓' if good else '✗'}[/] {escape(message)}")
            if not good:
                ok = False
                notes.append(message)
        return ok, notes

    def _wait_setup_done(self, timeout: float = 25.0) -> None:
        mark = self.link.mark()
        deadline = time.time() + timeout
        self.con.print("[grey50]    aguardando #SETUP_DONE do leitor...[/]")
        while time.time() < deadline:
            if any("SETUP_DONE" in ln.text.upper() for ln in self.link.lines_after(mark)):
                return
            time.sleep(0.1)

    def _wait_restart(self) -> bool:
        self.con.print("[yellow]    reiniciando... aguardando a serial voltar[/]")
        if not self.link.reconnect(40):
            return False
        deadline = time.time() + 40
        while time.time() < deadline:
            mark = self.link.mark()
            try:
                self.link.send("#ping")
            except serial.SerialException:
                time.sleep(0.5)
                continue
            time.sleep(1.5)
            if any(re.search(r"^#PONG", ln.text, re.I) for ln in self.link.lines_after(mark)):
                self.con.print("[green]    módulo respondeu #PONG após o restart[/]")
                return True
        return False

    def send_quiet(self, cmd: str, wait: float = 0.8) -> list[str]:
        """Envia um comando sem avaliar (restauração, preparação)."""
        step = Step(cmd, collect=wait, timeout=wait)
        return self.run_step(step, {}).lines

    # ------------------------------------------------------------------ baseline / tags
    def snapshot(self) -> None:
        self.con.rule("[bold]Lendo configuração atual do dispositivo")
        self.link.send("#read:off")
        time.sleep(0.5)
        result = self.run_step(Step("#get_config", [r"^#CFG:END"], timeout=5, quiet=True), {})
        self.cfg = {}
        for text in result.lines:
            match = re.match(r"^#CFG:([a-z_0-9]+)=(.*)$", text, re.I)
            if match:
                self.cfg[match.group(1).lower()] = match.group(2)
        modes = self.run_step(Step("#rf_modes", [r"^#RF_MODES:"], quiet=True), {})
        for text in modes.lines:
            match = re.match(r"^#RF_MODES:(.*)$", text, re.I)
            if match:
                self.dynamic["rf_modes"] = [m.strip() for m in match.group(1).split(",") if m.strip()]
        info = self.run_step(Step("#rf_modes_info", [r"^#RF_MODE_INFO:END"], quiet=True), {})
        self.rf_mode_desc = {}
        for text in info.lines:
            match = re.match(r"^#RF_MODE_INFO:(\d+)=(.*)$", text)
            if match:
                self.rf_mode_desc[match.group(1)] = match.group(2).strip()
        if not self.cfg:
            self.con.print("[red]Não foi possível ler #get_config. Verifique a porta e o firmware.[/]")
        else:
            self.con.print(f"[green]{len(self.cfg)} parâmetros lidos (usados para restaurar após os testes).[/]")

    def show_config(self) -> None:
        table = Table(title="Configuração atual (#get_config)", box=box.SIMPLE_HEAVY)
        table.add_column("chave", style="cyan")
        table.add_column("valor")
        for key, value in self.cfg.items():
            table.add_row(key, value or "-")
        self.con.print(table)

    def scan_tags(self, seconds: float = 4.0) -> list[TagInfo]:
        self.link.clear_tags()
        self.run_step(Step("#read:off", collect=0.6, quiet=True), {})
        self.run_step(Step("#read:on", [r"^#READ:ON"], timeout=3, collect=seconds), {})
        self.run_step(Step("#read:off", [r"^#READ:OFF"], timeout=3), {})
        tags = list(self.link.tags.values())
        if not tags:
            result = self.run_step(Step("#get_tags_all", [r"^#tags:"], timeout=3), {})
            for text in result.lines:
                tags.extend(parse_tags_line(text))
        return tags

    def pick_tag(self) -> bool:
        self.con.rule("[bold]Seleção de tag")
        if self.cfg.get("decode_gtin") == "on":
            self.con.print("[yellow]decode_gtin está ON: o EPC aparece decodificado. Desative-o para usar tags reais.[/]")
        tags: list[TagInfo] = []
        while not tags:
            self.ask_confirm("Coloque UMA tag na antena. Iniciar leitura agora?", True)
            tags = self.scan_tags()
            if not tags:
                self.con.print("[red]Nenhuma tag lida.[/]")
                if not self.ask_confirm("Tentar novamente?", True):
                    return False
        choices = [questionary.Choice(t.label(), value=i) for i, t in enumerate(tags)]
        index = self.ask_select("Qual tag usar nos testes?", choices)
        self.tag = tags[index]
        self.con.print(f"[green]Tag selecionada:[/] {escape(self.tag.label())}")
        if self.filter_mode == "tid" and not self.tag.tid:
            self.con.print("[yellow]Tag sem TID (read_tid off?). Filtro caiu para EPC.[/]")
        return True

    def ensure_tag(self) -> bool:
        if self.tag is not None:
            return True
        if self.auto:
            return False
        return self.pick_tag()

    def toggle_filter(self) -> None:
        self.filter_mode = "tid" if self.filter_mode == "epc" else "epc"
        self.con.print(f"Filtro das operações de tag: [bold]{self.filter_mode.upper()}[/]")

    # ------------------------------------------------------------------ execução de um caso
    def _plan_table(self, case: Case, params: dict[str, str]) -> Table:
        table = Table(box=box.SIMPLE_HEAVY, show_lines=True, expand=True)
        table.add_column("#", width=3)
        table.add_column("Comando a executar", style="bold")
        table.add_column("Resposta esperada")
        for i, step in enumerate(case.steps, 1):
            cmd = self.subst(step.cmd, params)
            if step.expect or step.check:
                expected = "\n".join(
                    ("NÃO: " if e.absent else "") + escape(e.desc or self.subst(e.pattern, params, regex=False))
                    for e in step.expect
                )
                if step.check:
                    expected += ("\n" if expected else "") + "validação específica"
            else:
                expected = "(sem resposta específica)"
            table.add_row(str(i), escape(cmd) + (f"\n[grey50]{escape(step.desc)}[/]" if step.desc else ""), expected)
        return table

    def _prompt_params(self, case: Case, params: dict[str, str]) -> None:
        for param in case.params:
            current = params.get(param.name, "")
            choices = param.choices
            if isinstance(choices, str):
                choices = self.dynamic.get(choices)
            if choices:
                options = [questionary.Choice(f"{c} - {self.rf_mode_desc[c]}" if param.choices == "rf_modes" and c in self.rf_mode_desc else c, value=c) for c in choices]
                default = current if current in choices else None
                params[param.name] = self._ask(
                    questionary.select(f"{param.label}:", choices=options, default=default)
                )
            else:
                params[param.name] = self.ask_text(f"{param.label}:", current).strip()

    def run_case(self, case: Case) -> CaseResult:
        self.con.print()
        self.con.rule(f"[bold yellow]{case.id}[/] - {escape(case.title)}")
        danger_text = {1: "[yellow]ALTERA a tag/rede (reversível)[/]", 2: "[bold red]IRREVERSÍVEL[/]"}
        body = escape(case.desc)
        if case.note:
            body += f"\n[grey70]{escape(case.note)}[/]"
        if case.danger:
            body += f"\nRisco: {danger_text[case.danger]}"
        self.con.print(Panel(body, title="O que será testado", border_style="yellow" if case.danger else "blue"))

        if case.danger and self.auto:
            return self._record(case, "SKIP", reason="teste com risco ignorado em modo automático")
        if case.needs_tag and not self.ensure_tag():
            return self._record(case, "SKIP", reason="sem tag selecionada")

        params = {p.name: self.subst(p.default, {}) for p in case.params}
        while True:
            self.con.print(self._plan_table(case, params))
            if params:
                self.con.print("[grey70]Parâmetros: " + ", ".join(f"{k}={escape(v)}" for k, v in params.items()) + "[/]")
            if self.auto:
                choice = "run"
            else:
                options = [questionary.Choice("Executar", "run")]
                if case.params:
                    options.append(questionary.Choice("Alterar parâmetros", "edit"))
                options += [
                    questionary.Choice("Pular este teste", "skip"),
                    questionary.Choice("Executar este e os próximos sem perguntar (pula testes de risco)", "auto"),
                    questionary.Choice("Voltar ao menu", "back"),
                ]
                choice = self.ask_select("Deseja executar este teste?", options)
            if choice == "edit":
                self._prompt_params(case, params)
                continue
            if choice == "skip":
                return self._record(case, "SKIP", reason="pulado pelo usuário")
            if choice == "back":
                raise UserAbort()
            if choice == "auto":
                self.auto = True
            break

        if case.danger == 2 and not self.auto:
            word = "CONFIRMAR"
            typed = self.ask_text(f"Operação IRREVERSÍVEL. Digite {word} para prosseguir:", "")
            if typed.strip() != word:
                return self._record(case, "SKIP", reason="confirmação não digitada")
        elif case.danger == 1 and not self.auto:
            if not self.ask_confirm("Esta operação altera a tag/configuração de rede. Continuar?", False):
                return self._record(case, "SKIP", reason="recusado pelo usuário")

        return self._execute(case, params)

    def _execute(self, case: Case, params: dict[str, str]) -> CaseResult:
        self.vars.clear()
        step_results: list[StepResult] = []
        failed = False
        for step in case.steps:
            if failed and not step.cleanup:
                continue
            result = self.run_step(step, params)
            step_results.append(result)
            if not result.ok:
                failed = True

        manual_ok = True
        if case.manual and not self.auto:
            manual_ok = self.ask_confirm(case.manual, True)
            if not manual_ok:
                failed = True

        self._restore(case, params)
        status = "FAIL" if failed else "PASS"
        reason = ""
        if failed:
            notes = [n for r in step_results for n in r.notes]
            reason = "; ".join(notes) if notes else ("validação manual negada" if not manual_ok else "")
        self.con.print(f"[bold {'green' if status == 'PASS' else 'red'}]>>> {status}[/] {escape(case.id)}")
        return self._record(case, status, step_results, reason)

    def _restore(self, case: Case, params: dict[str, str]) -> None:
        commands = [self.subst(c, params) for c in case.restore]
        commands = [c for c in commands if not self.unresolved(c)]
        if not commands:
            return
        if not self.auto and not self.ask_confirm(f"Restaurar configuração original ({len(commands)} comando(s))?", True):
            return
        self.con.print("[grey70]Restaurando configuração original...[/]")
        for cmd in commands:
            self.send_quiet(cmd, 0.6)
            if cmd.lower().startswith(SETUP_CMDS):
                self._wait_setup_done()

    def _record(self, case: Case, status: str, steps=None, reason: str = "") -> CaseResult:
        result = CaseResult(case.id, case.title, status, steps or [], reason)
        self.results.append(result)
        if status == "SKIP":
            self.con.print(f"[yellow]>>> SKIP[/] {escape(case.id)} ({escape(reason)})")
        return result

    # ------------------------------------------------------------------ resumo
    def summary(self, save: bool = True) -> None:
        if not self.results:
            self.con.print("[grey70]Nenhum teste executado ainda.[/]")
            return
        table = Table(title="Resumo da sessão", box=box.SIMPLE_HEAVY)
        table.add_column("Teste")
        table.add_column("Título")
        table.add_column("Resultado")
        table.add_column("Motivo")
        colors = {"PASS": "green", "FAIL": "red", "SKIP": "yellow"}
        for r in self.results:
            table.add_row(r.case_id, escape(r.title), f"[{colors[r.status]}]{r.status}[/]", escape(r.reason))
        self.con.print(table)
        counts = {s: sum(1 for r in self.results if r.status == s) for s in colors}
        self.con.print(
            f"[green]PASS {counts['PASS']}[/]  [red]FAIL {counts['FAIL']}[/]  [yellow]SKIP {counts['SKIP']}[/]"
        )
        if save:
            self.report_dir.mkdir(parents=True, exist_ok=True)
            path = self.report_dir / f"report_{datetime.now():%Y%m%d_%H%M%S}.json"
            data = [
                {
                    "id": r.case_id,
                    "title": r.title,
                    "status": r.status,
                    "reason": r.reason,
                    "steps": [{"cmd": s.cmd, "ok": s.ok, "rx": s.lines, "notes": s.notes} for s in r.steps],
                }
                for r in self.results
            ]
            path.write_text(json.dumps(data, indent=2, ensure_ascii=False), encoding="utf-8")
            self.con.print(f"[grey70]Relatório salvo em {path}[/]")

    # ------------------------------------------------------------------ comando livre
    def raw_console(self) -> None:
        self.con.print(
            Panel(
                "Digite comandos como '#ping' ou '#get_config'. Vazio ou 'sair' volta ao menu.\n"
                "Tudo que o dispositivo responder é exibido.",
                title="Console livre",
            )
        )
        while True:
            try:
                cmd = self.ask_text("comando>", "").strip()
            except UserAbort:
                return
            if cmd == "" or cmd.lower() in ("sair", "exit", "quit"):
                return
            self.run_step(Step(cmd, timeout=3, collect=1.0), {})


def select_cases(expr: str, cases: list[Case]) -> list[Case]:
    """Interpreta a seleção: '1,3,5-7', ids (ou glob, ex.: 'rf.*') e grupos ('g2')."""
    picked: list[Case] = []
    seen: set[str] = set()

    def add(case: Case) -> None:
        if case.id not in seen:
            seen.add(case.id)
            picked.append(case)

    groups = {}
    for case in cases:
        groups.setdefault(case.group, []).append(case)
    group_ids = list(groups)

    for token in [t.strip() for t in expr.split(",") if t.strip()]:
        range_match = re.fullmatch(r"(\d+)-(\d+)", token)
        group_match = re.fullmatch(r"g(\d+)", token, re.I)
        if range_match:
            start, end = int(range_match.group(1)), int(range_match.group(2))
            for n in range(start, end + 1):
                if 1 <= n <= len(cases):
                    add(cases[n - 1])
        elif token.isdigit():
            n = int(token)
            if 1 <= n <= len(cases):
                add(cases[n - 1])
        elif group_match:
            n = int(group_match.group(1))
            if 1 <= n <= len(group_ids):
                for case in groups[group_ids[n - 1]]:
                    add(case)
        else:
            for case in cases:
                if fnmatch.fnmatch(case.id, token) or case.group == token:
                    add(case)
    return picked
