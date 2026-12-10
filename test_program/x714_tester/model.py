"""Modelo declarativo dos testes: Case (teste) -> Steps (comando + respostas esperadas)."""

from __future__ import annotations

from dataclasses import dataclass, field
from typing import Callable, Optional, Union

# check(linhas_recebidas, tester) -> (ok, mensagem)
Check = Callable[[list[str], "object"], tuple[bool, str]]


@dataclass
class Expect:
    pattern: str  # regex (re.search, case-insensitive); aceita <placeholders>
    desc: str = ""
    absent: bool = False  # True: nenhuma linha pode casar


def E(pattern: str, desc: str = "", absent: bool = False) -> Expect:
    return Expect(pattern, desc, absent)


@dataclass
class Step:
    cmd: str
    expect: list[Union[str, Expect]] = field(default_factory=list)
    timeout: float = 3.0  # tempo máximo esperando as respostas
    collect: float = 0.0  # tempo mínimo de coleta (ex.: leitura de tags)
    desc: str = ""
    check: Optional[Check] = None
    capture: dict[str, str] = field(default_factory=dict)  # variável -> regex (grupo 1)
    quiet: bool = False  # oculta as linhas recebidas (mostra só a contagem)
    action: str = ""  # "restart" = reinicia e reconecta a serial
    cleanup: bool = False  # sempre executa, mesmo se um passo anterior falhou

    def __post_init__(self) -> None:
        self.expect = [Expect(e) if isinstance(e, str) else e for e in self.expect]


@dataclass
class Param:
    name: str
    label: str
    default: str = ""  # aceita <placeholders> (ex.: <cfg:rf_mode>, <epc>)
    choices: Union[list[str], str, None] = None  # lista fixa ou chave de Tester.dynamic


@dataclass
class Case:
    id: str
    title: str
    desc: str
    steps: list[Step]
    params: list[Param] = field(default_factory=list)
    needs_tag: bool = False
    danger: int = 0  # 0 = seguro, 1 = altera tag/rede (reversível), 2 = IRREVERSÍVEL
    restore: list[str] = field(default_factory=list)  # comandos para voltar à config original
    manual: str = ""  # pergunta de validação manual (ex.: "Ouviu o buzzer?")
    note: str = ""
    group: str = ""


@dataclass
class StepResult:
    cmd: str
    ok: bool
    lines: list[str]
    notes: list[str]


@dataclass
class CaseResult:
    case_id: str
    title: str
    status: str  # PASS | FAIL | SKIP
    steps: list[StepResult] = field(default_factory=list)
    reason: str = ""
