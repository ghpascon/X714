"""Catálogo de testes do firmware X714.

Cada Case descreve: o que testar, o(s) comando(s) enviados e as respostas esperadas.
Placeholders disponíveis nos comandos/expectativas:
  <param>        parâmetro do teste (editável antes de executar)
  <cfg:chave>    valor original lido de #get_config (restauração)
  <epc> <tid> <tag_type> <tag_value> <epc_prefix> <epc_other>   tag selecionada
  <var>          variável capturada por um passo anterior (Step.capture)
"""

from __future__ import annotations

import re

from .model import Case, E, Param, Step

GROUPS = [
    ("conn", "Conexão e informações"),
    ("read", "Leitura de tags"),
    ("mode", "Modos de envio e comportamento"),
    ("rf", "Parâmetros RFID do leitor"),
    ("ant", "Antenas e potência"),
    ("buzz", "Buzzer e indicadores"),
    ("gpo", "GPO"),
    ("tag", "Operações em tags (read/write/erase/lock/kill)"),
    ("prot", "Senhas e modo protegido"),
    ("net", "Rede, hotspot, webhook e prefixos"),
    ("err", "Erros e entradas inválidas"),
]

TAG_FULL = re.compile(r"^#T\+@([0-9A-Fa-f]+)\|([0-9A-Fa-f]*)\|(\d+)\|(-?[\d.]+)\|(on|off)$")
HEX = r"[0-9A-Fa-f]"
SETUP_DONE = E(r"^#SETUP_DONE", "leitor reconfigurado (#SETUP_DONE)")
OFF = Step("#read:off", collect=0.6, quiet=True, desc="garante que a leitura está parada")


# ---------------------------------------------------------------------- checks
def _tag_lines(lines: list[str]) -> list[str]:
    return [ln for ln in lines if ln.startswith("#T+")]


def check_tag_format(lines, t):
    tags = _tag_lines(lines)
    if not tags:
        return False, "nenhum #T+ recebido (há tag na antena?)"
    bad = [ln for ln in tags if not TAG_FULL.match(ln)]
    if bad:
        return False, f"formato inválido: {bad[0]}  (esperado #T+@EPC|TID|ANT|RSSI|on/off)"
    return True, f"{len(tags)} eventos #T+ com formato válido"


def check_empty_tid(lines, t):
    tags = _tag_lines(lines)
    if not tags:
        return False, "nenhum #T+ recebido"
    with_tid = [ln for ln in tags if (m := TAG_FULL.match(ln)) and m.group(2)]
    return (not with_tid), ("todas as tags sem TID (read_tid off)" if not with_tid else f"tag com TID: {with_tid[0]}")


def check_has_tid(lines, t):
    tags = _tag_lines(lines)
    hits = [ln for ln in tags if TAG_FULL.match(ln) and TAG_FULL.match(ln).group(2)]
    return bool(hits), ("TID presente nos eventos #T+" if hits else "nenhum #T+ com TID (tag/leitor sem suporte a TID?)")


def check_mask_prefix(lines, t):
    tags = _tag_lines(lines)
    if not tags:
        return False, "nenhum #T+ recebido com a máscara ativa (a tag selecionada deveria passar)"
    prefix = t.tag.epc[:4].upper()
    bad = [ln for ln in tags if not ln[4:].upper().startswith(prefix)]
    return (not bad), (f"todos os EPCs começam com {prefix}" if not bad else f"EPC fora da máscara: {bad[0]}")


def check_cfg_keys(lines, t):
    keys = [
        "antena_1", "session", "start_reading", "gpi_start", "gpi_stop_delay", "always_send", "simple_send",
        "simple_send_format", "keyboard", "decode_gtin", "buzzer_on", "buzzer_pwm", "buzzer_freq", "indicator_time",
        "read_interval", "hotspot_on", "hotspot_name", "dhcp_on", "static_ip", "gateway_ip", "subnet_mask",
        "wifi_ssid", "webhook_on", "webhook_url", "webhook_interval", "prefix", "write_prefix",
        "protected_inventory", "rf_mode", "read_tid", "q_value", "inv_target", "scan_time", "inv_mask",
        "write_retry", "write_power", "ant_check",
    ]
    present = {m.group(1).lower() for ln in lines if (m := re.match(r"^#CFG:([a-z_0-9]+)=", ln, re.I))}
    missing = [k for k in keys if k not in present]
    return (not missing), (f"{len(present)} chaves recebidas" if not missing else f"chaves ausentes: {', '.join(missing)}")


# ---------------------------------------------------------------------- helpers
def S(cmd: str, expect=None, **kw) -> Step:
    return Step(cmd, list(expect or []), **kw)


def onoff_case(group, id_, title, cmd, echo, key, desc, restore_extra=(), danger=0, note="", manual="", extra_expect_on=(), extra_expect_off=()):
    return Case(
        f"{group}.{id_}",
        title,
        desc,
        [
            S(f"{cmd}:on", [rf"^{echo}:on$", *extra_expect_on], timeout=3),
            S(f"{cmd}:off", [rf"^{echo}:off$", *extra_expect_off], timeout=3),
        ],
        restore=[f"{cmd}:<cfg:{key}>", *restore_extra],
        danger=danger,
        note=note,
        manual=manual,
        group=group,
    )


def value_case(group, id_, title, cmd, echo, key, default, label, desc, bad=None, bad_err="", get=None, setup=False, choices=None, note="", manual=""):
    steps = [S(f"{cmd}:<value>", [rf"^{echo}:<value>$"] + ([SETUP_DONE] if setup else []), timeout=25 if setup else 3)]
    if get:
        steps.append(S(get, [rf"^{echo}:<value>$"]))
    if bad is not None:
        steps.append(S(f"{cmd}:{bad}", [rf"^#ERROR:{bad_err}"], desc="valor inválido deve ser rejeitado"))
    return Case(
        f"{group}.{id_}",
        title,
        desc,
        steps,
        params=[Param("value", label, default, choices)],
        restore=[f"{cmd}:<cfg:{key}>"],
        note=note,
        manual=manual,
        group=group,
    )


def _cases() -> list[Case]:
    c: list[Case] = []

    # ================================================================= conn
    c += [
        Case("conn.ping", "Ping", "Verifica se o dispositivo responde.", [S("#ping", [r"^#PONG$"])]),
        Case("conn.ping_alias", "Ping sem '#'", "Alias legado 'ping'.", [S("ping", [r"^#PONG$"])]),
        Case("conn.case", "Comando em maiúsculas", "Os comandos não diferenciam maiúsculas de minúsculas.", [S("#PING", [r"^#PONG$"])]),
        Case("conn.get_state", "Estado da leitura", "Retorna #READING ou #IDLE.", [S("#get_state", [r"^#(READING|IDLE)$"])]),
        Case(
            "conn.get_info",
            "Informações do dispositivo",
            "Nome, MACs, IP, versão e alimentação.",
            [S("#get_info", [r"^#NAME:\S+", r"^#BT_MAC:", r"^#ETH_MAC:", r"^#IP:", r"^#VERSION:\S+", r"^#POWER:"], timeout=4)],
        ),
        Case("conn.get_serial", "Número de série", "Retorna o nome/serial do equipamento.", [S("#get_serial", [r"^#SERIAL:\S+"])]),
        Case(
            "conn.get_config",
            "Dump de configuração",
            "Imprime todas as variáveis configuráveis (#CFG:chave=valor) e termina com #CFG:END.",
            [S("#get_config", [r"^#CFG:antena_1=", r"^#CFG:rf_mode=", r"^#CFG:END$"], timeout=5, quiet=True, check=check_cfg_keys)],
        ),
        Case(
            "conn.multi",
            "Vários comandos em uma linha",
            "Uma linha '#a#b' é separada e cada comando é respondido.",
            [S("#ping#get_state#get_session", [r"^#PONG$", r"^#(READING|IDLE)$", r"^#SESSION:\d$"])],
        ),
        Case(
            "conn.set_cmd",
            "Lote #set_cmd",
            "Executa vários comandos separados por '|' em um único envio.",
            [S("#set_cmd:ping|get_state|get_session|get_read_interval", [r"^#PONG$", r"^#(READING|IDLE)$", r"^#SESSION:\d$", r"^#READ_INTERVAL:\d+$"])],
        ),
        Case(
            "conn.setup_reader",
            "Reaplicar setup no leitor",
            "Reconfigura o módulo UHF. Resposta imediata #SETUP_STARTED e depois #SETUP_DONE.",
            [S("#setup_reader", [r"^#SETUP_STARTED$", SETUP_DONE], timeout=25)],
        ),
        Case(
            "conn.restart",
            "Reiniciar o dispositivo",
            "Envia #restart (não há resposta direta), reconecta a serial e confirma com #ping.",
            [Step("#restart", action="restart", timeout=2)],
            note="A porta USB reenumera; o programa tenta reabrir automaticamente.",
            danger=1,
        ),
    ]

    # ================================================================= read
    c += [
        Case(
            "read.cycle",
            "Ciclo de leitura on/off",
            "Liga a leitura, confere o fluxo de tags e os estados #READING/#IDLE e o evento #READ:ON/#READ:OFF.",
            [
                OFF,
                S("#get_state", [r"^#IDLE$"]),
                S("#read:on", [r"^#READ:ON$"], timeout=3, collect=3, check=check_tag_format),
                S("#get_state", [r"^#READING$"]),
                S("#read:off", [r"^#READ:OFF$"], cleanup=True),
                S("#get_state", [r"^#IDLE$"], cleanup=True),
            ],
            needs_tag=True,
            note="#read:on/#read:off não têm resposta direta: o evento #READ:ON/OFF chega quando o estado muda.",
        ),
        Case(
            "read.tag_format",
            "Formato do stream de tags",
            "Cada tag chega como #T+@EPC|TID|ANT|RSSI|on/off.",
            [OFF, S("#read:on", [r"^#READ:ON$"], collect=3, check=check_tag_format), S("#read:off", [r"^#READ:OFF$"], cleanup=True)],
            needs_tag=True,
        ),
        Case("read.clear", "Limpar tags", "Esvazia a lista de tags lidas.", [S("#clear", [r"^#TAGS_CLEARED$"])]),
        Case(
            "read.get_tags",
            "Listar EPCs (#get_tags)",
            "Retorna os EPCs acumulados (#tags:@EPC@EPC...) e limpa a lista.",
            [
                OFF,
                S("#read:on", [r"^#READ:ON$"], collect=3, quiet=True),
                S("#read:off", [r"^#READ:OFF$"], collect=0.5),
                S("#get_tags", [rf"^#tags:(@{HEX}+)+$", r"^#TAGS_CLEARED$"]),
            ],
            needs_tag=True,
        ),
        Case(
            "read.get_tags_all",
            "Listar tags completas (#get_tags_all)",
            "Retorna @EPC|TID|ANT|RSSI para cada tag e limpa a lista.",
            [
                OFF,
                S("#read:on", [r"^#READ:ON$"], collect=3, quiet=True),
                S("#read:off", [r"^#READ:OFF$"], collect=0.5),
                S("#get_tags_all", [rf"^#tags:@{HEX}+\|{HEX}*\|\d+\|-?[\d.]+", r"^#TAGS_CLEARED$"]),
            ],
            needs_tag=True,
        ),
        Case(
            "read.read_tid",
            "Ler TID on/off",
            "Com read_tid off só o EPC é lido (TID vazio); com on o TID acompanha cada tag.",
            [
                OFF,
                S("#read_tid:off", [r"^#READ_TID:off$"]),
                S("#read:on", [r"^#READ:ON$"], collect=3, check=check_empty_tid),
                S("#read:off", [r"^#READ:OFF$"], collect=0.6, cleanup=True),
                S("#read_tid:on", [r"^#READ_TID:on$"], cleanup=True),
                S("#read:on", [r"^#READ:ON$"], collect=3, check=check_has_tid, cleanup=True),
                S("#read:off", [r"^#READ:OFF$"], cleanup=True),
            ],
            needs_tag=True,
            restore=["#read_tid:<cfg:read_tid>"],
        ),
    ]

    # ================================================================= mode
    c += [
        onoff_case("mode", "decode_gtin", "Decodificar GTIN", "#decode_gtin", "#DECODE_GTIN", "decode_gtin", "Converte EPC SGTIN em GTIN no stream de tags."),
        onoff_case("mode", "always_send", "Always send", "#always_send", "#ALWAYS_SEND", "always_send", "Envia tags também por todas as interfaces (ignora simple_send)."),
        onoff_case("mode", "gpi_start", "GPI start", "#gpi_start", "#GPI_START", "gpi_start", "Inicia/para a leitura pela entrada GPI."),
        Case(
            "mode.start_reading",
            "Start reading",
            "Liga/desliga a leitura automática (também altera o estado de leitura atual).",
            [
                S("#start_reading:on", [r"^#START_READING:on$", r"^#READ:ON$"], timeout=4),
                S("#start_reading:off", [r"^#START_READING:off$", r"^#READ:OFF$"], timeout=4, cleanup=True),
            ],
            restore=["#start_reading:<cfg:start_reading>", "#read:off"],
        ),
        Case(
            "mode.initreadtag",
            "initreadtag (legado)",
            "Alias legado para start_reading.",
            [S("initreadtag:on", [r"^#INIT_READ_TAG:on$", r"^#READ:ON$"], timeout=4), S("initreadtag:off", [r"^#INIT_READ_TAG:off$", r"^#READ:OFF$"], timeout=4, cleanup=True)],
            restore=["#start_reading:<cfg:start_reading>", "#read:off"],
        ),
        value_case("mode", "gpi_stop_delay", "GPI stop delay", "#gpi_stop_delay", "#GPI_STOP_DELAY", "gpi_stop_delay", "500", "Atraso (ms)", "Tempo que a leitura continua após o GPI desligar."),
        value_case(
            "mode", "read_interval", "Intervalo de leitura", "#read_interval", "#READ_INTERVAL", "read_interval", "100", "Intervalo (ms, mínimo 50)",
            "Intervalo mínimo entre envios da mesma tag.", bad="10", bad_err="Invalid read_interval", get="#get_read_interval",
        ),
        Case(
            "mode.simple_send_format",
            "Formato do simple_send",
            "Define o recorte do EPC: 'início;fim', 'rchlo' (=3;14), 'renner' ou vazio para desligar.",
            [
                S("#simple_send_format:2;10", [r"^#SIMPLE_SEND_FORMAT:2;10$"]),
                S("#get_simple_send_format", [r"^#SIMPLE_SEND_FORMAT:2;10$"]),
                S("#simple_send_format:rchlo", [r"^#SIMPLE_SEND_FORMAT:3;14$"]),
                S("#simple_send_format:renner", [r"^#SIMPLE_SEND_FORMAT:renner$"]),
                S("#simple_send_format:5;2", [r"^#ERROR:Invalid simple_send_format"], desc="fim <= início deve ser rejeitado"),
                S("#simple_send_format:", [r"^#SIMPLE_SEND_FORMAT:$"], desc="vazio limpa o formato"),
            ],
            restore=["#simple_send_format:<cfg:simple_send_format>"],
        ),
        onoff_case(
            "mode", "simple_send", "Simple send", "#simple_send", "#SIMPLE_SEND", "simple_send",
            "Envia só o EPC (recortado pelo formato) em vez do #T+.", danger=1,
            note="Com simple_send on o stream muda de formato; os ecos continuam chegando.",
        ),
        onoff_case(
            "mode", "keyboard", "Teclado HID", "#keyboard", "#KEYBOARD", "keyboard",
            "Envia as tags como teclado USB HID.", danger=1,
            note="Com HID ativo as respostas podem não voltar pela serial USB; a restauração é enviada de qualquer forma.",
        ),
        Case(
            "mode.readmode",
            "readmode (legado)",
            "'readmode hid' liga o teclado e 'readmode normal' volta para a serial.",
            [S("readmode hid", [r"^#READ_MODE:HID$"]), S("readmode normal", [r"^#READ_MODE:USB$"], cleanup=True)],
            danger=1,
            restore=["#keyboard:<cfg:keyboard>"],
        ),
    ]

    # ================================================================= rf
    c += [
        Case("rf.rf_modes", "Listar RF modes", "Lista os modos RF suportados.", [S("#rf_modes", [r"^#RF_MODES:\d+(,\d+)*$"])]),
        Case("rf.rf_modes_info", "Descrição dos RF modes", "Lista cada RF mode com modulação, Tari, LF e codificação.", [S("#rf_modes_info", [r"^#RF_MODE_INFO:5=", r"^#RF_MODE_INFO:END$"], timeout=5, collect=1.0)]),
        Case(
            "rf.rf_mode",
            "Trocar RF mode",
            "Configura o RF mode, o leitor é reconfigurado e o valor ativo é conferido no módulo.",
            [
                S("#rf_mode:<value>", [r"^#RF_MODE:<value>$", SETUP_DONE], timeout=25),
                S("#get_rf_mode", [r"^#RF_MODE:<value>$", r"^#RF_MODE_READER:<value>$"], timeout=5),
                S("#rf_mode:9999", [r"^#ERROR:Invalid rf_mode"], desc="modo inexistente deve ser rejeitado"),
            ],
            params=[Param("value", "RF mode", "<cfg:rf_mode>", "rf_modes")],
            restore=["#rf_mode:<cfg:rf_mode>"],
        ),
        value_case("rf", "q_value", "Q value", "#q_value", "#Q_VALUE", "q_value", "4", "Q (0-15)", "Parâmetro Q do anticolisão Gen2.", bad="16", bad_err="Invalid q_value"),
        Case(
            "rf.inv_target",
            "Inventory target A/B",
            "Alterna o target do inventário Gen2.",
            [
                S("#inv_target:a", [r"^#INV_TARGET:A$"]),
                S("#inv_target:b", [r"^#INV_TARGET:B$"]),
                S("#inv_target:z", [r"^#ERROR:Invalid inv_target"], desc="valor inválido"),
            ],
            restore=["#inv_target:<cfg:inv_target>"],
        ),
        value_case("rf", "scan_time", "Scan time", "#scan_time", "#SCAN_TIME", "scan_time", "10", "Scan time (x100 ms, 0-255)", "Tempo de varredura por antena.", bad="300", bad_err="Invalid scan_time"),
        Case(
            "rf.session",
            "Sessão Gen2",
            "Define e lê a sessão (0-3). Valor acima do máximo volta para 0.",
            [
                S("#session:<value>", [r"^#SESSION:<value>$"]),
                S("#get_session", [r"^#SESSION:<value>$"]),
                S("gen2session:1", [r"^#GEN2_SESSION:1$"], desc="alias legado"),
                S("#session:9", [r"^#SESSION:0$"], desc="fora do limite -> 0"),
            ],
            params=[Param("value", "Sessão", "2", ["0", "1", "2", "3"])],
            restore=["#session:<cfg:session>"],
        ),
        Case(
            "rf.inv_mask",
            "Máscara de inventário (sintaxe)",
            "Configura/limpa a máscara. Formato: off | <epc|tid|user>;<bit_inicial>;<hex>.",
            [
                S("#inv_mask:epc;32;e280", [r"^#INV_MASK:epc;32;e280$"]),
                S("#inv_mask:off", [r"^#INV_MASK:off$"]),
                S("#inv_mask:foo;1;zz", [r"^#ERROR:Invalid inv_mask"], desc="máscara inválida"),
            ],
            restore=["#inv_mask:<cfg:inv_mask>"],
        ),
        Case(
            "rf.inv_mask_tag",
            "Máscara filtra a tag selecionada",
            "Aplica máscara com o início do EPC da tag e confere que todas as leituras respeitam a máscara.",
            [
                OFF,
                S("#inv_mask:epc;32;<epc_prefix>", [r"^#INV_MASK:epc;32;<epc_prefix>$"]),
                S("#read:on", [r"^#READ:ON$"], collect=4, check=check_mask_prefix),
                S("#read:off", [r"^#READ:OFF$"], cleanup=True),
            ],
            needs_tag=True,
            restore=["#inv_mask:<cfg:inv_mask>"],
        ),
        Case(
            "rf.inventory_config",
            "Config de inventário",
            "Resumo em uma linha dos parâmetros de inventário.",
            [S("#get_inventory_config", [r"^#INVENTORY_CONFIG:rf_mode=\d+;read_tid=(on|off);q_value=\d+;target=[ab];scan_time=\d+;mask=\S+;session=\d$"])],
        ),
        Case(
            "rf.reader_config",
            "Config do leitor (lista)",
            "Uma linha por parâmetro do leitor.",
            [S("#get_reader_config", [r"^#RF_MODE:\d+$", r"^#READ_TID:", r"^#Q_VALUE:", r"^#INV_TARGET:", r"^#SCAN_TIME:", r"^#INV_MASK:", r"^#SESSION:", r"^#WRITE_RETRY:", r"^#WRITE_POWER:", r"^#ANT_CHECK:"], timeout=4)],
        ),
        value_case("rf", "write_retry", "Tentativas de escrita", "#write_retry", "#WRITE_RETRY", "write_retry", "3", "Tentativas (0-7)", "Retentativas do módulo em operações de escrita.", bad="9", bad_err="Invalid write_retry", setup=True),
        Case(
            "rf.write_power",
            "Potência de escrita",
            "'auto' usa a potência de leitura; ou um valor em dBm.",
            [
                S("#write_power:<value>", [r"^#WRITE_POWER:<value>$", SETUP_DONE], timeout=25),
                S("#write_power:auto", [r"^#WRITE_POWER:auto$", SETUP_DONE], timeout=25),
                S("#write_power:200", [r"^#ERROR:Invalid write_power"], desc="acima do máximo"),
            ],
            params=[Param("value", "Potência (dBm)", "20")],
            restore=["#write_power:<cfg:write_power>"],
        ),
        Case(
            "rf.ant_check",
            "Verificação de antena",
            "Liga/desliga a checagem de antena conectada.",
            [S("#ant_check:on", [r"^#ANT_CHECK:on$", SETUP_DONE], timeout=25), S("#ant_check:off", [r"^#ANT_CHECK:off$", SETUP_DONE], timeout=25), S("#ant_check:x", [r"^#ERROR:Invalid ant_check"])],
            restore=["#ant_check:<cfg:ant_check>"],
        ),
        Case(
            "rf.reader_info",
            "Info do módulo UHF",
            "Consulta firmware, tipo, protocolos, frequências e potência do módulo.",
            [S("#get_reader_info", [r"^#READER_INFO:fw=\S+;type=\S+;protocols=\S+;freq_max=\S+;freq_min=\S+;power=\d+;scan_time=\S+;ant=\S+;check_ant=\S+"], timeout=5)],
        ),
        Case("rf.temperature", "Temperatura do módulo", "Lê a temperatura interna.", [S("#get_temp", [r"^#TEMPERATURA:-?\d+"], timeout=5)]),
    ]

    # ================================================================= ant
    ant_restore = [f"#set_ant:{n},<cfg:antena_{n}>" for n in range(1, 5)]
    c += [
        Case(
            "ant.get_power",
            "Ler potência",
            "Potência atual da antena 1.",
            [S("#get_power", [r"^#ANT_POWER:\d+$"])],
        ),
        Case(
            "ant.read_power",
            "Potência de todas as antenas",
            "Define a potência de leitura em todas as antenas e confere com #get_power.",
            [S("#read_power:<value>", [r"^#POWER:<value>$"]), S("#get_power", [r"^#ANT_POWER:<value>$"])],
            params=[Param("value", "Potência (dBm)", "20")],
            restore=ant_restore,
        ),
        Case(
            "ant.readpower",
            "readpower (legado)",
            "Alias legado de #read_power.",
            [S("readpower:<value>", [r"^#READ_POWER:<value>$"]), S("#get_power", [r"^#ANT_POWER:<value>$"])],
            params=[Param("value", "Potência (dBm)", "18")],
            restore=ant_restore,
        ),
        Case(
            "ant.set_ant",
            "Configurar uma antena",
            "Formato #set_ant:n,on/off,potência,rssi_mínimo.",
            [S("#set_ant:<n>,on,<power>,<rssi>", [r"^#ANT_CONFIGURED:<n>,on,<power>,<rssi>$"]), S("#get_config", [r"^#CFG:antena_<n>=on,<power>,<rssi>$"], quiet=True, timeout=5)],
            params=[Param("n", "Antena (1-4)", "1", ["1", "2", "3", "4"]), Param("power", "Potência (dBm)", "20"), Param("rssi", "RSSI mínimo", "150")],
            restore=ant_restore,
        ),
        Case(
            "ant.set_ant_off",
            "Desativar/ativar antena",
            "Desliga a antena e confere no dump; restaura depois.",
            [S("#set_ant:<n>,off,20,150", [r"^#ANT_CONFIGURED:<n>,off,"]), S("#get_config", [r"^#CFG:antena_<n>=off,"], quiet=True, timeout=5)],
            params=[Param("n", "Antena (1-4)", "2", ["1", "2", "3", "4"])],
            restore=ant_restore,
        ),
        Case(
            "ant.measure_rl",
            "Return loss da antena",
            "Mede o return loss (dB) da antena, com ou sem frequência em kHz.",
            [S("#measure_rl:<n>", [r"^#RETURN_LOSS:<n>:\d+$"], timeout=8), S("#measure_rl:<n>,915000", [r"^#RETURN_LOSS:<n>:\d+$"], timeout=8)],
            params=[Param("n", "Antena", "1")],
            note="Requer antena conectada.",
        ),
    ]

    # ================================================================= buzz
    c += [
        onoff_case("buzz", "buzzer", "Buzzer on/off", "#buzzer", "#BUZZER", "buzzer_on", "Liga/desliga o buzzer.", manual="O buzzer ficou habilitado/desabilitado conforme os comandos?"),
        onoff_case("buzz", "buzzer_pwm", "Buzzer PWM", "#buzzer_pwm", "#BUZZER_PWM", "buzzer_pwm", "Alterna o buzzer entre ativo e PWM com frequência configurável."),
        Case(
            "buzz.freq",
            "Frequência do buzzer (PWM)",
            "Define a frequência (limites 100-10000 Hz), lê de volta e testa o clamp nos limites.",
            [
                S("#buzzer_pwm:on", [r"^#BUZZER_PWM:on$"]),
                S("#buzzer:on", [r"^#BUZZER:on$"]),
                S("#set_buzzer_freq:<value>", [r"^#BUZZER_FREQ:<value>$"]),
                S("#get_buzzer_freq", [r"^#BUZZER_FREQ:<value>$"]),
                S("#set_buzzer_freq:50", [r"^#BUZZER_FREQ:100$"], desc="abaixo do mínimo -> 100"),
                S("#set_buzzer_freq:20000", [r"^#BUZZER_FREQ:10000$"], desc="acima do máximo -> 10000"),
            ],
            params=[Param("value", "Frequência (Hz)", "2700")],
            restore=["#set_buzzer_freq:<cfg:buzzer_freq>", "#buzzer_pwm:<cfg:buzzer_pwm>", "#buzzer:<cfg:buzzer_on>"],
        ),
        Case(
            "buzz.listen",
            "Ouvir o buzzer na leitura",
            "Faz uma leitura com tag e pede confirmação de que o buzzer soou com a frequência configurada.",
            [
                OFF,
                S("#buzzer:on", [r"^#BUZZER:on$"]),
                S("#set_buzzer_freq:<value>", [r"^#BUZZER_FREQ:<value>$"]),
                S("#read:on", [r"^#READ:ON$"], collect=3, quiet=True),
                S("#read:off", [r"^#READ:OFF$"], cleanup=True),
            ],
            params=[Param("value", "Frequência (Hz)", "2700")],
            needs_tag=True,
            restore=["#set_buzzer_freq:<cfg:buzzer_freq>", "#buzzer:<cfg:buzzer_on>"],
            manual="O buzzer soou ao ler a tag?",
        ),
        Case(
            "buzz.indicator_time",
            "Tempo dos indicadores",
            "Duração (ms) do buzzer/LED ao ler uma tag.",
            [S("#set_indicator_time:<value>", [r"^#INDICATOR_TIME:<value>$"]), S("#get_indicator_time", [r"^#INDICATOR_TIME:<value>$"])],
            params=[Param("value", "Tempo (ms)", "300")],
            restore=["#set_indicator_time:<cfg:indicator_time>"],
        ),
    ]

    # ================================================================= gpo
    c += [
        Case(
            "gpo.toggle",
            "Acionar GPO",
            "Liga e desliga uma saída GPO.",
            [S("#gpo:<n>,on", [r"^#GPO:<n>,ON$"]), S("#gpo:<n>,off", [r"^#GPO:<n>,OFF$"], collect=1, cleanup=True)],
            params=[Param("n", "GPO (1-4)", "1", ["1", "2", "3", "4"])],
            restore=["#gpo:<n>,off"],
            manual="A saída/LED do GPO acionou e desligou?",
        ),
        Case("gpo.bad_format", "GPO com formato inválido", "Falta o estado: deve retornar erro.", [S("#gpo:1", [r"^#ERROR:Invalid command format"])]),
    ]

    # ================================================================= tag (operações)
    tf = "<tag_type>;<tag_value>"
    c += [
        Case(
            "tag.read_user",
            "Ler bloco USER",
            "Lê 2 words da memória USER.",
            [OFF, S(f"#read_data:user;0;2;00000000;{tf}", [rf"^#READ_DATA:OK:\w+;0;{HEX}{{8}}$"], timeout=6)],
            needs_tag=True,
        ),
        Case(
            "tag.read_epc_bank",
            "Ler banco EPC",
            "Lê CRC/PC/EPC (words 0-7).",
            [OFF, S(f"#read_data:epc;0;8;00000000;{tf}", [rf"^#READ_DATA:OK:\w+;0;{HEX}{{32}}$"], timeout=6)],
            needs_tag=True,
        ),
        Case(
            "tag.read_tid_bank",
            "Ler banco TID",
            "Lê o TID (6 words = 24 hex) e compara com o TID lido no inventário, se existir.",
            [OFF, S(f"#read_data:tid;0;6;00000000;{tf}", [rf"^#READ_DATA:OK:\w+;0;{HEX}{{24}}$"], timeout=6)],
            needs_tag=True,
        ),
        Case(
            "tag.read_reserved",
            "Ler banco RESERVED",
            "Lê as senhas (kill/access). Pode falhar se estiver bloqueado.",
            [OFF, S(f"#read_data:reserved;0;4;00000000;{tf}", [rf"^#READ_DATA:OK:\w+;0;{HEX}{{16}}$"], timeout=6)],
            needs_tag=True,
        ),
        Case(
            "tag.read_custom",
            "Ler bloco (parâmetros livres)",
            "Escolha banco, endereço e tamanho.",
            [OFF, S(f"#read_data:<mem>;<addr>;<words>;<pwd>;{tf}", [rf"^#READ_DATA:OK:\w+;<addr>;{HEX}+$"], timeout=6)],
            params=[Param("mem", "Banco", "user", ["user", "epc", "tid", "reserved"]), Param("addr", "Endereço (words)", "0"), Param("words", "Quantidade (words)", "4"), Param("pwd", "Senha (8 hex)", "00000000")],
            needs_tag=True,
        ),
        Case(
            "tag.read_not_found",
            "Ler tag inexistente",
            "Filtro com EPC que não existe: deve falhar com #READ_DATA:ERROR e #READER_ERROR.",
            [S("#read:off", collect=0.6, quiet=True), S("#read_data:user;0;2;00000000;epc;DEADBEEFDEADBEEFDEADBEEF", [r"^#READ_DATA:ERROR", r"^#READER_ERROR:"], timeout=10)],
        ),
        Case(
            "tag.read_invalid",
            "Ler com parâmetros inválidos",
            "Banco, tamanho e senha inválidos são rejeitados antes de ir ao módulo.",
            [
                S("#read_data:xyz;0;2;00000000;epc;AABB", [r"^#READ_DATA:ERROR:invalid memory bank"]),
                S("#read_data:user;0;0;00000000;epc;AABB", [r"^#READ_DATA:ERROR:invalid length"]),
                S("#read_data:user;0;2;1234;epc;AABB", [r"^#READ_DATA:ERROR:invalid password"]),
                S("#read_data:user;0;2;00000000;epc;ZZ", [r"^#READ_DATA:ERROR:invalid target"]),
            ],
        ),
        Case(
            "tag.write_read_back",
            "Escrever bloco USER e ler de volta",
            "Lê o valor original, grava <data>, confere com leitura e restaura o original.",
            [
                OFF,
                S(f"#read_data:user;0;2;<pwd>;{tf}", [rf"^#READ_DATA:OK:\w+;0;{HEX}{{8}}$"], timeout=6, capture={"orig": rf"^#READ_DATA:OK:\w+;0;({HEX}{{8}})$"}),
                S(f"#write_block:user;0;<data>;<pwd>;{tf}", [r"^#TAG_WRITE:OK$"], timeout=8),
                S(f"#read_data:user;0;2;<pwd>;{tf}", [rf"^#READ_DATA:OK:\w+;0;<data>$"], timeout=6),
                S(f"#write_block:user;0;<orig>;<pwd>;{tf}", [r"^#TAG_WRITE:OK$"], timeout=8, cleanup=True, desc="restaura o valor original"),
            ],
            params=[Param("data", "Dados (8 hex)", "A1B2C3D4"), Param("pwd", "Senha de acesso", "00000000")],
            needs_tag=True,
            danger=1,
        ),
        Case(
            "tag.erase",
            "Apagar bloco USER",
            "Apaga 2 words (zera), confere e restaura o conteúdo original.",
            [
                OFF,
                S(f"#read_data:user;0;2;<pwd>;{tf}", [rf"^#READ_DATA:OK:\w+;0;{HEX}{{8}}$"], timeout=6, capture={"orig": rf"^#READ_DATA:OK:\w+;0;({HEX}{{8}})$"}),
                S(f"#erase:user;0;2;<pwd>;{tf}", [r"^#ERASE:OK$"], timeout=8),
                S(f"#read_data:user;0;2;<pwd>;{tf}", [r"^#READ_DATA:OK:\w+;0;00000000$"], timeout=6),
                S(f"#write_block:user;0;<orig>;<pwd>;{tf}", [r"^#TAG_WRITE:OK$"], timeout=8, cleanup=True, desc="restaura o conteúdo original"),
            ],
            params=[Param("pwd", "Senha de acesso", "00000000")],
            needs_tag=True,
            danger=1,
        ),
        Case(
            "tag.write_invalid",
            "Escrever com parâmetros inválidos",
            "TID é somente leitura; hex ímpar e senha inválida são rejeitados.",
            [
                S("#write_block:tid;0;1122;00000000;epc;AABB", [r"^#TAG_WRITE:ERROR:invalid memory bank"]),
                S("#write_block:user;0;123;00000000;epc;AABB", [r"^#TAG_WRITE:ERROR:invalid data"]),
                S("#write_block:user;0;1122;12;epc;AABB", [r"^#TAG_WRITE:ERROR:invalid password"]),
            ],
        ),
        Case(
            "tag.write_epc",
            "Gravar novo EPC (#write)",
            "Troca o EPC para <epc_other> e depois volta ao EPC original.",
            [
                OFF,
                S("#write:<epc_other>;<pwd>;epc;<epc>", [r"^#TAG_WRITE:OK$"], timeout=8),
                S("#write:<epc>;<pwd>;epc;<epc_other>", [r"^#TAG_WRITE:OK$"], timeout=8, cleanup=True, desc="restaura o EPC original"),
            ],
            params=[Param("pwd", "Senha de acesso", "00000000")],
            needs_tag=True,
            danger=1,
            note="O filtro é sempre o EPC (o EPC muda no meio do teste).",
        ),
        Case(
            "tag.lock_unlock",
            "Lock e unlock da memória USER",
            "Trava a memória USER com a senha de acesso e abre novamente.",
            [
                OFF,
                S(f"#lock:user;password;<pwd>;{tf}", [r"^#LOCK:OK$"], timeout=8),
                S(f"#lock:user;open;<pwd>;{tf}", [r"^#LOCK:OK$"], timeout=8, cleanup=True, desc="destrava"),
            ],
            params=[Param("pwd", "Senha de acesso", "00000000")],
            needs_tag=True,
            danger=1,
        ),
        Case(
            "tag.write_lock",
            "Gravar com lock (#write_lock) e desbloquear",
            "Grava senha + EPC novo e trava (lock epc+access) numa chamada; tenta regravar com a senha padrão 00000000 "
            "(deve falhar); destrava com a senha; regrava com a senha (deve funcionar) e devolve EPC e senha originais.",
            [
                OFF,
                S(
                    "#write_lock:<epc_other>;00000000;epc;<epc>;<new>;epc,access",
                    [r"^#WRITE_LOCK:OK$", r"^#TAG_INFO:op=write_lock;step=4/4;action=lock_access;target=epc;epc=<epc>;"],
                    timeout=25,
                    desc="senha + EPC + lock em sequência (4 passos); #TAG_INFO identifica a tag alvo",
                ),
                S(
                    "#write:<epc>;00000000;epc;<epc_other>",
                    [r"^#TAG_WRITE:ERROR", r"^#TAG_INFO:op=write_epc;target=epc;epc=<epc_other>;"],
                    timeout=10,
                    desc="regravar com a senha padrão deve falhar (EPC protegido)",
                ),
                S("#lock:epc;open;<new>;epc;<epc_other>", [r"^#LOCK:OK$", r"^#TAG_INFO:op=lock;"], timeout=8, desc="destrava o EPC com a senha"),
                S("#lock:access;open;<new>;epc;<epc_other>", [r"^#LOCK:OK$"], timeout=8, desc="destrava a senha de acesso"),
                S("#write:<epc>;<new>;epc;<epc_other>", [r"^#TAG_WRITE:OK$", r"^#TAG_INFO:op=write_epc;"], timeout=8, desc="regrava com a senha: deve funcionar"),
                S("#write_block:reserved;2;00000000;<new>;epc;<epc>", [r"^#TAG_WRITE:OK$"], timeout=8, cleanup=True, desc="volta a senha de acesso para 00000000 (reserved, words 2-3)"),
            ],
            params=[Param("new", "Nova senha (8 hex)", "11223344")],
            needs_tag=True,
            danger=1,
            note="EPC de qualquer tamanho (2 a 15 words); <epc_other> deve ser diferente do EPC atual. Se o teste falhar no meio, a tag pode ficar com EPC/senha trocados.",
        ),
        Case(
            "tag.write_lock_invalid",
            "#write_lock com parâmetros inválidos",
            "Entradas inválidas são rejeitadas antes de ir ao módulo.",
            [
                S("#write_lock:AA", [r"^#ERROR:Usage #write_lock"]),
                S("#write_lock:AAB;00000000;epc;AABB;11223344", [r"^#WRITE_LOCK:ERROR:invalid epc"]),
                S("#write_lock:AABB;00000000;epc;CCDD;00000000", [r"^#WRITE_LOCK:ERROR:new password cannot be zero"]),
                S("#write_lock:AABB;1234;epc;CCDD;11223344", [r"^#WRITE_LOCK:ERROR:invalid password"]),
                S("#write_lock:AABB;00000000;epc;CCDD;11223344;foo", [r"^#WRITE_LOCK:ERROR:invalid areas"]),
            ],
        ),
        Case(
            "tag.lock_guards",
            "Proteções do lock/kill",
            "Operações permanentes sem ';confirm' e kill com senha zero devem ser recusadas (nada é executado na tag).",
            [
                S("#lock:user;permlock;00000000;epc;AABB", [r"^#LOCK:ERROR:permanent protection needs"]),
                S("#lock:user;permopen;00000000;epc;AABB", [r"^#LOCK:ERROR:permanent protection needs"]),
                S("#lock:foo;open;00000000;epc;AABB", [r"^#LOCK:ERROR:invalid area"]),
                S("#lock:user;foo;00000000;epc;AABB", [r"^#LOCK:ERROR:invalid protection"]),
                S("#kill:11111111;epc;AABB", [r"^#KILL:ERROR:kill is irreversible"]),
                S("#kill:00000000;epc;AABB;confirm", [r"^#KILL:ERROR:kill password cannot be zero"]),
            ],
        ),
        Case(
            "tag.lock_permanent",
            "Lock PERMANENTE (permlock USER)",
            "Trava definitivamente a memória USER da tag selecionada.",
            [OFF, S(f"#lock:user;permlock;<pwd>;{tf};confirm", [r"^#LOCK:OK$"], timeout=8)],
            params=[Param("pwd", "Senha de acesso", "00000000")],
            needs_tag=True,
            danger=2,
        ),
        Case(
            "tag.kill",
            "KILL da tag",
            "Inutiliza DEFINITIVAMENTE a tag selecionada. A senha de kill precisa estar gravada na tag e ser diferente de zero.",
            [OFF, S(f"#kill:<kpwd>;{tf};confirm", [r"^#KILL:OK$"], timeout=8)],
            params=[Param("kpwd", "Senha de kill (8 hex)", "11111111")],
            needs_tag=True,
            danger=2,
            note="Para preparar a tag: #write_block:reserved;0;<kill_pwd>;00000000;epc;<epc> (words 0-1 = kill password).",
        ),
    ]

    # ================================================================= prot
    c += [
        Case(
            "prot.change_password",
            "Trocar senha de acesso",
            "Define uma nova senha de acesso e volta à original (00000000).",
            [
                OFF,
                S("#change_password:<epc>;<new>;00000000", [r"^#LOCK:OK$"], timeout=8),
                S("#change_password:<epc>;00000000;<new>", [r"^#LOCK:OK$"], timeout=8, cleanup=True, desc="restaura a senha 00000000"),
            ],
            params=[Param("new", "Nova senha (8 hex)", "11223344")],
            needs_tag=True,
            danger=1,
            note="Exige EPC de 24 hex.",
        ),
        Case(
            "prot.protected_mode",
            "Modo protegido da tag",
            "Ativa e desativa o modo protegido (usa a senha informada) e restaura a senha para 00000000.",
            [
                OFF,
                S("#protected_mode:<epc>;<pwd>;on", [r"^#TAG_PROTECTED:OK$"], timeout=10),
                S("#protected_mode:<epc>;<pwd>;off", [r"^#TAG_PROTECTED:OK$"], timeout=10, cleanup=True),
                S("#change_password:<epc>;00000000;<pwd>", [r"^#LOCK:OK$"], timeout=8, cleanup=True, desc="restaura a senha 00000000"),
            ],
            params=[Param("pwd", "Senha (8 hex)", "11223344")],
            needs_tag=True,
            danger=1,
        ),
        Case(
            "prot.protected_inventory",
            "Inventário protegido",
            "Habilita o inventário protegido com senha, lê o estado e desabilita.",
            [
                S("#protected_inventory:on;<pwd>", [r"^#PROTECTED_INVENTORY:ENABLED$"], timeout=5),
                S("#get_protected_inventory", [r"^#PROTECTED_INVENTORY:ENABLED$", r"^#PROTECTED_INVENTORY_PASSWORD:<pwd>$"]),
                S("#protected_inventory:off;<pwd>", [r"^#PROTECTED_INVENTORY:DISABLED$"], timeout=5, cleanup=True),
                S("#protected_inventory:x", [r"^#ERROR:Invalid enable parameter"]),
            ],
            params=[Param("pwd", "Senha (8 hex)", "00000000")],
            restore=["#protected_inventory:<cfg:protected_inventory>"],
        ),
    ]

    # ================================================================= net
    c += [
        Case(
            "net.hotspot",
            "Hotspot",
            "Liga/desliga o hotspot (efeito completo após reiniciar).",
            [S("#hotspot:on", [r"^#HOTSPOT:ON$"]), S("#hotspot:off", [r"^#HOTSPOT:OFF$"])],
            restore=["#hotspot:<cfg:hotspot_on>"],
            danger=1,
        ),
        Case(
            "net.hotspot_name",
            "Nome do hotspot",
            "Define o SSID do hotspot (vale após reiniciar). Vazio = nome padrão.",
            [S("#hotspot_name:<value>", [r"^#HOTSPOT_NAME:<value>$"]), S("#get_config", [r"^#CFG:hotspot_name=<value>$"], quiet=True, timeout=5)],
            params=[Param("value", "Nome do hotspot", "X714-TEST")],
            restore=["#hotspot_name:<cfg:hotspot_name>"],
        ),
        Case(
            "net.dhcp",
            "DHCP on/off",
            "Alterna DHCP/IP estático da ethernet (reinicia a conexão de rede).",
            [S("#dhcp:on", [r"^#DHCP:ENABLED$"], timeout=6), S("#dhcp:off", [r"^#DHCP:DISABLED$"], timeout=6)],
            restore=["#dhcp:<cfg:dhcp_on>"],
            danger=1,
        ),
        Case(
            "net.static_ip",
            "IP estático / gateway / máscara",
            "Define os três parâmetros de rede e os restaura em seguida.",
            [
                S("#static_ip:<ip>", [r"^#STATIC_IP:<ip>$"], timeout=6),
                S("#gateway_ip:<gw>", [r"^#GATEWAY_IP:<gw>$"], timeout=6),
                S("#subnet_mask:<mask>", [r"^#SUBNET_MASK:<mask>$"], timeout=6),
            ],
            params=[Param("ip", "IP", "192.168.1.150"), Param("gw", "Gateway", "192.168.1.1"), Param("mask", "Máscara", "255.255.255.0")],
            restore=["#static_ip:<cfg:static_ip>", "#gateway_ip:<cfg:gateway_ip>", "#subnet_mask:<cfg:subnet_mask>"],
            danger=1,
        ),
        Case(
            "net.wifi_ssid",
            "SSID do Wi-Fi",
            "Define o SSID (o padrão é o valor atual para não alterar nada). Vazio não tenta conectar.",
            [S("#wifi_ssid:<value>", [r"^#WIFI_SSID:<value>$"], timeout=5)],
            params=[Param("value", "SSID", "<cfg:wifi_ssid>")],
            restore=["#wifi_ssid:<cfg:wifi_ssid>"],
            danger=1,
            note="#wifi_password:<senha> também existe, mas a senha não é exportada em #get_config e não pode ser restaurada.",
        ),
        Case(
            "net.webhook",
            "Webhook on/off",
            "Habilita/desabilita o envio por webhook.",
            [S("#webhook:on", [r"^#WEBHOOK:ENABLED$"]), S("#webhook:off", [r"^#WEBHOOK:DISABLED$"])],
            restore=["#webhook:<cfg:webhook_on>"],
        ),
        Case(
            "net.webhook_url",
            "URL e intervalo do webhook",
            "Define a URL e o intervalo (ms) do webhook.",
            [S("#webhook_url:<url>", [r"^#WEBHOOK_URL:<url>$"]), S("#webhook_interval:<ms>", [r"^#WEBHOOK_INTERVAL:<ms>$"])],
            params=[Param("url", "URL", "http://192.168.1.10:5001"), Param("ms", "Intervalo (ms)", "5000")],
            restore=["#webhook_url:<cfg:webhook_url>", "#webhook_interval:<cfg:webhook_interval>"],
        ),
        Case(
            "net.prefix",
            "Prefixo de leitura",
            "Define e lê o prefixo adicionado às leituras.",
            [S("#prefix:<value>", [r"^#PREFIX:<value>$"]), S("#get_prefix", [r"^#PREFIX:<value>$"])],
            params=[Param("value", "Prefixo", "TST")],
            restore=["#prefix:<cfg:prefix>"],
        ),
        Case(
            "net.write_prefix",
            "Prefixo de escrita",
            "Define e lê o prefixo usado na gravação de EPC.",
            [S("#write_prefix:<value>", [r"^#WRITE_PREFIX:<value>$"]), S("#get_write_prefix", [r"^#WRITE_PREFIX:<value>$"])],
            params=[Param("value", "Prefixo", "AB")],
            restore=["#write_prefix:<cfg:write_prefix>"],
        ),
    ]

    # ================================================================= err
    c += [
        Case("err.invalid_cmd", "Comando inexistente", "Comando desconhecido retorna #INVALID_CMD.", [S("#comando_que_nao_existe", [r"^#INVALID_CMD:"])]),
        Case(
            "err.usage",
            "Mensagens de uso",
            "Comandos de tag com argumentos faltando mostram a sintaxe correta.",
            [
                S("#read_data:user", [r"^#ERROR:Usage #read_data"]),
                S("#write_block:user", [r"^#ERROR:Usage #write_block"]),
                S("#erase:user", [r"^#ERROR:Usage #erase"]),
                S("#lock:user", [r"^#ERROR:Usage #lock"]),
                S("#kill:1", [r"^#ERROR:Usage #kill"]),
            ],
        ),
        Case(
            "err.invalid_values",
            "Valores inválidos de configuração",
            "Valores fora da faixa devem retornar #ERROR sem alterar nada.",
            [
                S("#rf_mode:abc", [r"^#ERROR:Invalid rf_mode"]),
                S("#q_value:99", [r"^#ERROR:Invalid q_value"]),
                S("#inv_target:z", [r"^#ERROR:Invalid inv_target"]),
                S("#scan_time:999", [r"^#ERROR:Invalid scan_time"]),
                S("#write_retry:99", [r"^#ERROR:Invalid write_retry"]),
                S("#read_tid:maybe", [r"^#ERROR:Invalid read_tid"]),
                S("#ant_check:x", [r"^#ERROR:Invalid ant_check"]),
                S("#read_interval:10", [r"^#ERROR:Invalid read_interval"]),
            ],
        ),
        Case(
            "err.bad_format",
            "Formato inválido de #set_ant/#gpo/#write",
            "Faltando campos retornam erro explicativo.",
            [
                S("#set_ant:1", [r"^#ERROR:Invalid command format"]),
                S("#set_ant:1,on", [r"^#ERROR:Invalid command format"]),
                S("#gpo:1", [r"^#ERROR:Invalid command format"]),
                S("#write:", [r"^#ERROR:Missing EPC or password"]),
                S("#write:ZZ;00000000", [r"^#ERROR:Invalid EPC"]),
                S("#change_password:123;00000000", [r"^#ERROR:Invalid EPC"]),
                S("#protected_mode:abc", [r"^#ERROR:Missing parameters"]),
            ],
        ),
    ]

    for case in c:
        if not case.group:
            case.group = case.id.split(".", 1)[0]
    return c


def build_catalog() -> list[Case]:
    cases = _cases()
    order = {key: i for i, (key, _) in enumerate(GROUPS)}
    cases.sort(key=lambda case: order[case.group])  # sort estável: mantém a ordem dentro do grupo
    return cases


def group_title(group: str) -> str:
    return dict(GROUPS).get(group, group)
