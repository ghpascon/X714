"""Validador interativo do firmware X714 via serial.

Uso:
    poetry install
    poetry run python main.py --port /dev/ttyACM0
    poetry run python main.py --list            # lista os testes
    poetry run python main.py --run "conn.*,rf.q_value" --yes   # execução sem perguntas
"""

from __future__ import annotations

import argparse
import sys
from datetime import datetime
from pathlib import Path

import questionary
import serial
from rich import box
from rich.console import Console
from rich.panel import Panel
from rich.table import Table

from x714_tester.catalog import GROUPS, build_catalog, group_title
from x714_tester.link import SerialLink, find_device_ports, list_serial_ports
from x714_tester.model import Case
from x714_tester.runner import Tester, UserAbort, select_cases

REPORT_DIR = Path(__file__).parent / "reports"
RISK = {0: "", 1: "[yellow]altera tag/rede[/]", 2: "[bold red]IRREVERSÍVEL[/]"}


def print_catalog(console: Console, cases: list[Case]) -> None:
    table = Table(title="Testes disponíveis", box=box.SIMPLE_HEAVY)
    table.add_column("#", justify="right")
    table.add_column("Grupo")
    table.add_column("ID", style="cyan")
    table.add_column("Teste")
    table.add_column("Tag", justify="center")
    table.add_column("Risco")
    group_index = {key: i + 1 for i, (key, _) in enumerate(GROUPS)}
    last_group = None
    for n, case in enumerate(cases, 1):
        group = f"g{group_index[case.group]} {group_title(case.group)}" if case.group != last_group else ""
        last_group = case.group
        table.add_row(str(n), group, case.id, case.title, "sim" if case.needs_tag else "", RISK[case.danger])
    console.print(table)


def choose_port(console: Console, requested: str | None) -> str:
    if requested:
        return requested
    found = find_device_ports()
    if len(found) == 1:
        console.print(f"Dispositivo X714 (VID=1, PID=1) encontrado em [bold]{found[0]}[/]")
        return found[0]
    if len(found) > 1:
        answer = questionary.select("Mais de um X714 (VID=1, PID=1) encontrado:", choices=found).ask()
        if answer is None:
            sys.exit(0)
        return answer
    console.print("[yellow]Nenhum dispositivo com VID=1 / PID=1 encontrado; listando todas as portas.[/]")
    ports = list_serial_ports()
    if not ports:
        console.print("[red]Nenhuma porta serial encontrada. Use --port.[/]")
        sys.exit(1)
    if len(ports) == 1:
        console.print(f"Porta: [bold]{ports[0][0]}[/] ({ports[0][1]})")
        return ports[0][0]
    answer = questionary.select("Porta serial do dispositivo:", choices=[questionary.Choice(f"{dev}  {desc}", dev) for dev, desc in ports]).ask()
    if answer is None:
        sys.exit(0)
    return answer


def run_list(tester: Tester, cases: list[Case], show_summary: bool = True) -> None:
    if not cases:
        tester.con.print("[yellow]Nenhum teste selecionado.[/]")
        return
    start = len(tester.results)
    try:
        for case in cases:
            tester.run_case(case)
    except UserAbort:
        tester.con.print("[yellow]Voltando ao menu.[/]")
    except serial.SerialException as exc:
        tester.con.print(f"[red]Erro de serial: {exc}[/]")
    finally:
        tester.auto = False
    if show_summary and len(tester.results) > start:
        tester.con.rule("[bold]Resultado desta execução")
        tester.summary(save=False)


def pick_groups(cases: list[Case]) -> list[Case]:
    choices = [questionary.Choice(f"{title} ({sum(1 for c in cases if c.group == key)} testes)", key) for key, title in GROUPS]
    keys = questionary.checkbox("Grupos (espaço marca, Enter confirma):", choices=choices).ask()
    return [c for c in cases if c.group in (keys or [])]


def pick_cases(cases: list[Case]) -> list[Case]:
    choices: list = []
    last = None
    for case in cases:
        if case.group != last:
            choices.append(questionary.Separator(f"--- {group_title(case.group)} ---"))
            last = case.group
        risk = {1: "  [altera tag/rede]", 2: "  [IRREVERSÍVEL]"}.get(case.danger, "")
        choices.append(questionary.Choice(f"{case.id}  {case.title}{risk}", case))
    return questionary.checkbox("Testes (espaço marca, Enter confirma):", choices=choices).ask() or []


def main_menu(tester: Tester, cases: list[Case]) -> None:
    console = tester.con
    while True:
        tag = tester.tag.epc if tester.tag else "nenhuma"
        console.print()
        console.print(
            Panel(
                f"Porta: [bold]{tester.link.port}[/] @ {tester.link.baud}    Tag: [bold]{tag}[/]    "
                f"Filtro: [bold]{tester.filter_mode.upper()}[/]    Testes: {len(cases)}    Executados: {len(tester.results)}",
                title="X714 - Validador serial",
                border_style="green",
            )
        )
        options = [
            questionary.Choice("Executar todos os testes (guiado)", "all"),
            questionary.Choice("Escolher grupos de testes", "groups"),
            questionary.Choice("Escolher testes individuais", "cases"),
            questionary.Choice("Selecionar por expressão (ex.: 1,3,5-7 | g2 | rf.*)", "expr"),
            questionary.Choice("Selecionar tag para os testes", "tag"),
            questionary.Choice("Alternar filtro das operações de tag (EPC/TID)", "filter"),
            questionary.Choice("Ver configuração atual (#get_config)", "config"),
            questionary.Choice("Comando livre (console)", "raw"),
            questionary.Choice("Resumo da sessão / salvar relatório", "summary"),
            questionary.Choice("Sair", "exit"),
        ]
        choice = questionary.select("O que deseja fazer?", choices=options).ask()
        if choice in (None, "exit"):
            return
        try:
            if not tester.link.connected:
                console.print("[red]Serial desconectada. Reinicie o programa.[/]")
                return
            if choice == "all":
                run_list(tester, cases)
            elif choice == "groups":
                run_list(tester, pick_groups(cases))
            elif choice == "cases":
                run_list(tester, pick_cases(cases))
            elif choice == "expr":
                print_catalog(console, cases)
                expr = questionary.text("Seleção (números, faixas 5-7, gN, ids ou glob):").ask()
                if expr:
                    run_list(tester, select_cases(expr, cases))
            elif choice == "tag":
                tester.pick_tag()
            elif choice == "filter":
                tester.toggle_filter()
            elif choice == "config":
                tester.snapshot()
                tester.show_config()
            elif choice == "raw":
                tester.raw_console()
            elif choice == "summary":
                tester.summary()
        except UserAbort:
            console.print("[yellow]Cancelado.[/]")
        except serial.SerialException as exc:
            console.print(f"[red]Erro de serial: {exc}[/]")


def main() -> int:
    parser = argparse.ArgumentParser(description="Validador interativo do firmware X714 via serial")
    parser.add_argument("--port", help="porta serial (ex.: /dev/ttyACM0). Sem isso, lista e pergunta.")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--list", action="store_true", help="apenas lista os testes e sai")
    parser.add_argument("--run", metavar="SEL", help="executa a seleção (números, faixas, gN, ids/glob) e sai")
    parser.add_argument("--yes", action="store_true", help="com --run: não pergunta nada (pula testes de risco)")
    parser.add_argument("--compact", action="store_true", help="resume a saída (esconde passos silenciosos e limita eventos #T+)")
    args = parser.parse_args()

    console = Console()
    cases = build_catalog()
    if args.list:
        print_catalog(console, cases)
        return 0

    port = choose_port(console, args.port)
    REPORT_DIR.mkdir(parents=True, exist_ok=True)
    link = SerialLink(port, args.baud, REPORT_DIR / f"session_{datetime.now():%Y%m%d_%H%M%S}.log")
    try:
        link.open()
    except (OSError, serial.SerialException) as exc:
        console.print(f"[red]Não foi possível abrir {port}: {exc}[/]")
        return 1

    tester = Tester(link, console, REPORT_DIR)
    tester.verbose = not args.compact
    try:
        tester.snapshot()
        if args.run:
            selected = select_cases(args.run, cases)
            tester.auto = args.yes
            run_list(tester, selected, show_summary=False)
            tester.summary()
            return 1 if any(r.status == "FAIL" for r in tester.results) else 0
        main_menu(tester, cases)
        tester.summary()
    except (KeyboardInterrupt, UserAbort):
        console.print("\n[yellow]Interrompido.[/]")
    finally:
        link.shutdown()
    return 0


if __name__ == "__main__":
    sys.exit(main())
