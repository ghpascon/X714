#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/docs/api.md"
# X714 Web API (v1)

Esta documentacao descreve a API HTTP usada pelo frontend do X714.

## Autenticacao

Todas as rotas HTML e API exigem autenticacao HTTP Basic.

- Usuario: `smartx`
- Senha: `smartx12345`
- Sessao de autenticacao: 5 minutos

## Formato padrao de resposta

### Sucesso simples

```json
{
  "status": "ok"
}
```

### Erro

```json
{
  "status": "error",
  "message": "mensagem do erro"
}
```

### Sucesso com dados

```json
{
  "status": "ok",
  "data": {}
}
```

## Rotas HTML

- `GET /`
- `GET /reader`
- `GET /ant_config`
- `GET /reader_config`
- `GET /reader_modes`
- `GET /tag_tools`
- `GET /gpo_test`
- `GET /eth_config`
- `GET /webhook_config`
- `GET /xgrid_config`
- `GET /prefix`
- `GET /protected_inventory`
- `GET /wifi_config`
- `GET /style.css`
- `GET /FONT_SMARTX.woff`

## API

### Configuração unificada

- `GET /api/v1/config`
- `POST /api/v1/config`

O GET retorna o mapa atual em `data`, com tipos JSON nativos e chaves em ordem alfabética. O keepalive XGrid usa o mesmo `get_config()` para seu objeto `config`, portanto a configuração também sai nessa ordem. Indicadores somente de leitura (limites do buzzer e presença de credenciais) ficam em `meta` e não devem ser enviados no patch. O POST recebe um patch parcial: chaves omitidas permanecem inalteradas. O mapa inteiro é validado antes de qualquer alteração; chave desconhecida, tipo incorreto ou valor fora da faixa retorna `400` sem aplicar o patch.

Exemplo de atualização:

```json
{
  "prefix": "LOJA-",
  "read_interval": 250,
  "antenna_1": { "active": true, "power": 30, "rssi": 45 },
  "rf_mode": 5
}
```

As chaves seguem os nomes da configuração persistida (`session`, `start_reading`, `dhcp_on`, `wifi_ssid`, `webhook_url`, `rf_mode`, `inv_mask`, etc.). Antenas são objetos `antenna_1` até `antenna_4` com propriedades parciais `active`, `power` e `rssi`. `write_power` aceita `"auto"` ou um inteiro. Campos booleanos usam `true`/`false`. O XGrid também aceita `xgrid_on`, `xgrid_url`, `xgrid_username`, `xgrid_password`, `xgrid_ca_cert` (certificado raiz PEM para HTTPS), `xgrid_keepalive_interval` (segundos, mínimo 5) e `xgrid_refresh_interval` (minutos, mínimo 1). Enviar `xgrid_password: ""` mantém a senha atual; a senha do XGrid nunca é retornada.

O GET desta API retorna as senhas configuradas de Wi-Fi e do inventário protegido, tanto no mapa de configuração quanto nos endpoints específicos autenticados. A única senha redigida é `xgrid_password`, sempre retornada como string vazia. Para todos os campos de senha, valor omitido ou vazio significa manter a senha atual: isso vale para o POST de configuração, endpoints específicos e comandos seriais, sem reconfigurar a rede/leitor por causa apenas do campo vazio. Para substituir uma senha, envie valor não vazio válido. O payload de saída XGrid inclui as demais credenciais de configuração e força `xgrid_password` vazia. Esses endpoints devem permanecer protegidos por autenticação; proteja também o endpoint XGrid e os registros do servidor de destino.

Após sucesso, a resposta inclui `restart_required`. Wi-Fi e hotspot (incluindo limpar `wifi_ssid` para voltar ao modo AP) são reconfigurados em tempo real; ao trocar nome/modo do AP, clientes podem precisar reconectar. Mudanças de leitor/antena agendam o setup do leitor; `read_tid` limpa o inventário em memória; Ethernet reaplica a configuração de IP. Prefixo e webhook são aplicados em tempo real. A configuração unificada e os endpoints legados de configuração solicitam persistência no próximo ciclo do loop; setters seriais de configuração também enfileiram a gravação. O salvamento periódico permanece como recuperação.

As rotas agrupadas antigas continuam disponíveis para compatibilidade. As páginas de configuração fornecidas usam `/api/v1/config`.

### Health

- `GET /api/v1/status`

Resposta: status da API.

### XGrid

- `GET /api/v1/xgrid/status`

Retorna o estado do cliente XGrid, usuário/role autenticados, último código HTTP, erro recente e tempos desde o login/último sucesso. Token e senha nunca são incluídos. Consulte [docs/xgrid.md](xgrid.md) para contrato de envio, login e jobs `config_reader`.

A tela de configuração é `/xgrid_config`, acessível também pelo botão **XGRID CONFIG** na página HOME.

### Device

- `GET /api/v1/device/info`

Retorna dados do equipamento:

- `name`
- `bt_mac`
- `eth_mac`
- `ip`
- `version`
- `power`

- `POST /api/v1/device/restart`

Reinicia o dispositivo.

### Rede Wi-Fi

A conexão Wi-Fi em modo estação do X714 aceita somente redes **2,4 GHz (802.11 b/g/n)**. Redes **5 GHz não são suportadas**. Em roteadores com SSID combinado, habilite a banda 2,4 GHz e, se necessário, separe os nomes das bandas para conectar o leitor à rede correta. A tela `/wifi_config` mostra este aviso.

### Reader

- `GET /api/v1/reader/state`

Retorna estado de leitura:

- `reading` (bool)
- `reading_label` (ON/OFF)
- `temperature`
- `total_tags`
- `button_label`
- `button_enabled`

- `POST /api/v1/reader/toggle-reading`

Alterna estado de leitura (quando permitido).

- `POST /api/v1/reader/clear-tags`

Limpa tags lidas.

- `GET /api/v1/reader/tags`

Retorna snapshot de tags em `data`:

- `index`
- `epc`
- `tid`
- `antenna`
- `rssi`

- `GET /api/v1/reader/rf-modes`

Lista os RF modes validos em `data` (array), a descricao de cada um em `descriptions` (mesma ordem) e o padrao em `default`.

- `GET /api/v1/reader/info`

Informacoes do modulo leitor em `data`: `setup_done`, `valid`, `fw`, `type`, `protocols`, `freq_max`, `freq_min`, `power`, `scan_time`, `ant_mask`, `check_ant`, `temperature`. Os campos do modulo ficam validos depois de `#get_reader_info` (feito no setup).

- `POST /api/v1/reader/command`

Executa um comando do parser serial (mesma sintaxe, iniciando com `#`; ate 300 caracteres). A resposta nao vem no corpo: leia em `/events` usando `since`.

```json
{ "cmd": "#read_data:user;0;4;00000000;epc;E2801170200000000000AAAA" }
```

Resposta: `{ "status": "ok", "since": 41 }`. Comando sem `#` retorna `400`.

- `GET /api/v1/reader/events?since=N`

Retorna as respostas `#...` geradas pelo equipamento (exceto o fluxo de tags) com numero de sequencia maior que `N`:

```json
{
  "status": "ok",
  "seq": 45,
  "events": ["#READ_DATA:OK:user;0;0011223344556677"]
}
```

Guarde `seq` e use como `since` na proxima chamada. O buffer e circular; eventos antigos sao descartados. Usado pela pagina `/tag_tools`.

### Reader Modes

- `GET /api/v1/reader/modes`

Retorna:

- `start_reading`
- `gpi_start`
- `always_send`
- `simple_send`
- `simple_send_format` (formato `inicio;fim`, com fim exclusivo; exemplo `3;14`)
- `keyboard`
- `buzzer_on`
- `buzzer_pwm` (`false` = buzzer ativo, `true` = passivo via PWM)
- `buzzer_freq` (Hz; usado com `buzzer_pwm`)
- `buzzer_freq_min` / `buzzer_freq_max` (somente leitura: limites, 100 e 10000)
- `decode_gtin`
- `indicator_time`

- `POST /api/v1/reader/modes`

Atualiza um ou mais campos por JSON.

Exemplo:

```json
{
  "always_send": true,
  "simple_send_format": "3;14",
  "indicator_time": 2500
}
```

### Reader Config

- `GET /api/v1/reader/config`

Retorna:

- `simple_send`
- `simple_send_format`
- `session`
- `gpi_stop_delay`
- `read_interval` (ms, minimo 50)
- `rf_mode` (padrao 5)
- `read_tid` (bool; `false` le somente EPC)
- `q_value` (0-15)
- `inv_target` (`a` ou `b`)
- `scan_time` (0-255, x100 ms)
- `inv_mask` (`off`, `mem;hex` ou `mem;addr_bits;hex`; tamanho em bits calculado pelo hex; GET retorna sempre a forma completa)
- `write_retry` (0-7)
- `write_power` (0 = auto)
- `ant_check` (bool)

- `POST /api/v1/reader/config`

Todos os campos sao opcionais; valores invalidos retornam `400`. O setup do modulo e reaplicado ao salvar.

Exemplo:

```json
{
  "session": 2,
  "gpi_stop_delay": 1000,
  "read_interval": 100,
  "rf_mode": 5,
  "read_tid": false,
  "q_value": 6,
  "inv_target": "a",
  "scan_time": 0,
  "inv_mask": "epc;32;e280",
  "write_retry": 3,
  "write_power": 0,
  "ant_check": false
}
```

### Antenna Config

- `GET /api/v1/antenna/config`

Retorna array `data` com:

- `id`
- `active`
- `power`
- `rssi`

- `POST /api/v1/antenna/config`

Exemplo:

```json
{
  "antennas": [
    { "id": 1, "active": true, "power": 25, "rssi": -70 },
    { "id": 2, "active": false, "power": 20, "rssi": -75 }
  ]
}
```

### GPO

- `GET /api/v1/gpo`

Retorna array booleano em `data` com estados dos GPOs.

- `POST /api/v1/gpo/toggle`

Body:

```json
{
  "index": 1
}
```

### Network - Ethernet

- `GET /api/v1/network/ethernet`

Retorna:

- `dhcp_on`
- `static_ip`
- `gateway_ip`
- `subnet_mask`
- `connected`
- `current_ip`

- `POST /api/v1/network/ethernet`

Exemplo:

```json
{
  "dhcp_on": false,
  "static_ip": "192.168.1.120",
  "gateway_ip": "192.168.1.1",
  "subnet_mask": "255.255.255.0"
}
```

### Network - Wi-Fi

- `GET /api/v1/network/wifi`

Retorna:

- `wifi_ssid`
- `wifi_password_configured` (boolean; segredo nunca é retornado)
- `hotspot_name` (aplicado em tempo real; vazio = nome padrao)
- `connected`
- `current_ip`

- `POST /api/v1/network/wifi`

Exemplo:

```json
{
  "wifi_ssid": "MinhaRede",
  "wifi_password": "MinhaSenha",
  "hotspot_name": "X714-BANCADA"
}
```

### Webhook

- `GET /api/v1/webhook`

Retorna:

- `webhook_on`
- `webhook_url`
- `webhook_interval`

- `POST /api/v1/webhook`

Exemplo:

```json
{
  "webhook_on": true,
  "webhook_url": "https://example.com/webhook",
  "webhook_interval": 10000
}
```

### Prefix

- `GET /api/v1/prefix`

Retorna `prefix`.

- `POST /api/v1/prefix`

Exemplo:

```json
{
  "prefix": "ABC"
}
```

### Protected Inventory

- `GET /api/v1/protected-inventory`

Retorna:

- `enabled`
- `password_configured` (boolean; segredo nunca é retornado)

- `POST /api/v1/protected-inventory`

Exemplo:

```json
{
  "enabled": true,
  "password": "A1B2C3D4"
}
```

Regras de senha:

- 8 caracteres hexadecimais (0-9, A-F)
- vazio = `00000000`

### Update

- `POST /api/v1/system/update/firmware`
- `POST /api/v1/system/update/filesystem`

Upload via `multipart/form-data` com campo `firmware`.
