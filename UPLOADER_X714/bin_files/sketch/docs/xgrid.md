#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/docs/xgrid.md"
# Integração XGrid

## Configuração

A integração é configurada pelo patch `POST /api/v1/config` ou pelo comando serial `#set_config:{JSON}`. Campos:

- `xgrid_on`: habilita/desabilita (padrão `false`).
- `xgrid_url`: URL base, `http://` ou `https://`, sem necessidade de incluir as rotas.
- `xgrid_username` / `xgrid_password`: credenciais de login.
- `xgrid_ca_cert`: certificado raiz PEM para validar a cadeia TLS. Envie o PEM como string JSON; `\\n` é aceito. HTTPS falha fechado sem CA; não há modo `setInsecure()`.
- `xgrid_keepalive_interval`: intervalo de envio em segundos (padrão 30; mínimo 5).
- `xgrid_refresh_interval`: intervalo para novo login em minutos (padrão 15; mínimo 1).

A única senha que não é devolvida por `get_config()` é `xgrid_password`, sempre enviada como string vazia. Em todos os patches/jobs, senha omitida ou vazia significa manter o valor atual, sem limpar senha nem disparar reconfiguração por causa daquele campo. As outras credenciais de configuração (incluindo Wi‑Fi e inventário protegido) são retornadas nos mapas de configuração e no keepalive. Para substituir qualquer senha, envie uma nova string não vazia válida. O token existe somente em RAM e nunca é salvo em `config.txt`. O certificado CA é público e pode ser retornado dentro da configuração.

Também é possível configurar por comandos seriais diretos (todos passam pela mesma validação de `#set_config` e são salvos):

- `#xgrid_on:on` / `#xgrid_on:off`
- `#xgrid_url:http://servidor:8000`
- `#xgrid_username:usuario`
- `#xgrid_password:nova-senha` (a resposta confirma somente `CONFIGURED`; o valor não é ecoado)
- `#xgrid_keepalive_interval:30` (5–3600 segundos)
- `#xgrid_refresh_interval:15` (1–1440 minutos)
- `#get_xgrid_status` consulta conexão/autenticação sem revelar senha ou token.

Para configurar certificado CA, prefira `#set_config:{JSON}` com `xgrid_ca_cert` como string PEM e `\\n` entre linhas; certificados extensos podem exceder o tamanho do buffer de um comando serial direto. A integração só conecta depois que estiver habilitada e URL, usuário e senha estiverem configurados.

Exemplo de configuração:

```json
{
  "xgrid_on": true,
  "xgrid_url": "https://xgrid.exemplo.com",
  "xgrid_username": "Renan",
  "xgrid_password": "senha-configurada-localmente",
  "xgrid_ca_cert": "-----BEGIN CERTIFICATE-----\\n...\\n-----END CERTIFICATE-----\\n",
  "xgrid_keepalive_interval": 30,
  "xgrid_refresh_interval": 15
}
```

A integração inicia mesmo com o hotspot desabilitado, se houver conexão de rede configurada. O cliente HTTP XGrid roda em uma task de rede isolada; o acesso ao leitor, às tags, à configuração e a `myserial` continua no loop principal. A antiga `Core0Task` foi removida e as rotinas de RGB, pinos e salvamento periódico passaram para esse loop. A classe `WEBHOOK` e suas rotas/configurações permanecem compatíveis; seu envio legado continua síncrono.

## Login e renovação

O firmware faz `POST {xgrid_url}/api/auth/login` com `Content-Type: application/json`:

```json
{
  "username": "Renan",
  "password": "senha-configurada-localmente"
}
```

A resposta precisa ser 2xx e conter um `token` não vazio. Se `role` for `master`, o firmware rejeita a sessão, não envia keepalive e informa `rejected_role` no status. Para qualquer outro role, guarda o usuário e o role e usa o token no header `Authorization: Bearer <token>`.

A cada `xgrid_refresh_interval` minutos, o firmware descarta o token e faz um novo login. Não há refresh-token separado. Uma resposta 4xx no keepalive invalida o token e força novo login; falhas de rede, 3xx e 5xx são erros e ficam sujeitas a nova tentativa. A task aplica uma espera de 15 segundos após falha de login e não registra senha, token ou header de autenticação. HTTPS valida a cadeia usando o certificado PEM configurado em `xgrid_ca_cert` e falha fechado se o campo estiver vazio. O endpoint deve responder com status HTTP de erro (não 200) quando a operação falhar.

## Exemplo de envio keepalive

A rota é `POST {xgrid_url}/api/x714/keepalive`. O firmware envia JSON com `serial_number`, `tags`, `status` e `config`. O bearer é enviado somente no header. Cada requisição leva no máximo 50 tags (cada objeto contém EPC, TID, antena e RSSI); a outbox mantém até 200 tags pendentes. Se a fila atingir a capacidade antes do intervalo configurado, o envio é disparado imediatamente. Após um lote aceito, lotes restantes são enviados em sequência; há no máximo um POST XGrid em andamento por vez. Se a outbox encher antes de conseguir escoar, as tags mais antigas são descartadas e `dropped_tags_total`/log de overflow informam o total. Se não há tags, `tags` é `[]` e ainda assim ocorre o heartbeat no intervalo configurado.

```http
POST /api/x714/keepalive HTTP/1.1
Host: xgrid.exemplo.com
Content-Type: application/json
Authorization: Bearer <token>
```

```json
{
  "config": {
    "protected_inventory_password": "00000000",
    "session": 1,
    "wifi_password": "senha-wifi-atual",
    "wifi_ssid": "rede-leitor",
    "xgrid_keepalive_interval": 30,
    "xgrid_password": "",
    "xgrid_username": "Renan"
  },
  "serial_number": "SMTX-0123456789AB",
  "status": {
    "connected": true,
    "network": "ethernet",
    "network_connected": true,
    "reading": true,
    "reader_ready": true,
    "temperature": 32,
    "tag_count": 1,
    "tags_in_payload": 1,
    "uptime_seconds": 86400
  },
  "tags": [
    {
      "antenna": 1,
      "epc": "300833B2DDD9014000000000",
      "rssi": 45,
      "tid": "E28011700000020F4C123456"
    }
  ]
}
```

No objeto `status`, `connected` e `reader_ready` refletem `setup_done` (leitor conectado/pronto), e `reading` reflete `read_on`. `network_connected` informa separadamente se Ethernet ou Wi-Fi está conectado; `network` indica a interface ativa. `tag_count` informa tags pendentes na outbox XGrid e `tags_in_payload` quantas estão neste POST.

`config` é a configuração canônica gerada por `get_config(include_secrets=true)`: pode conter as demais credenciais armazenadas (por exemplo, Wi-Fi e inventário protegido), mas `xgrid_password` é sempre string vazia. O token nunca faz parte do payload. O XGrid deve proteger esse endpoint e não persistir/logar credenciais sem necessidade.

Tags só são removidas da fila XGrid depois de uma resposta 2xx. O XGrid possui uma outbox própria, separada do buffer consumido pelo webhook; sucesso do webhook não apaga tags ainda pendentes no XGrid e vice-versa. A confirmação remove somente as instâncias do lote enviado, de modo que leituras novas (inclusive uma tag repetida) durante a requisição permanecem pendentes. Respostas não 2xx preservam as tags para uma tentativa posterior. Cada fila tem capacidade fixa de 300 tags; quando cheia, a política existente remove a tag mais antiga. Depois de uma resposta não 2xx, a próxima tentativa ocorre no próximo intervalo configurado, sem retry apertado.

## Exemplo de recebimento e job de configuração

Resposta de sucesso (qualquer 2xx) com um job, no formato retornado pelo servidor:

```json
{
  "message": "Keepalive recebido",
  "received": 1,
  "updated": 1,
  "ignored": 0,
  "unknown_devices": [],
  "jobs": [
    {
      "serial_number": "SMTX-0123456789AB",
      "type": "config_reader",
      "data": {
        "reader": {
          "txPower": 28,
          "session": 1,
          "rssiFilter": -120,
          "inventoryMode": "EPC_TID",
          "region": -1
        },
        "app": {
          "buzzerEnabled": true,
          "readTid": true,
          "rssiFilter": -120,
          "prefixes": []
        },
        "api": {
          "enabled": true,
          "port": 5000,
          "bindAddress": "0.0.0.0"
        }
      }
    }
  ],
  "server_time": "2026-12-17T14:14:17.000000+00:00"
}
```

O firmware percorre `jobs` e só aplica itens cujo `serial_number` corresponda a `get_esp_name()` e `type` seja exatamente `config_reader`. `data` em formato plano usa o schema completo de `CONFIG_FILE::set_config()` (o mesmo de `#set_config` e da API web), incluindo configurações de antena/leitor, Wi-Fi e Ethernet como `dhcp_on`, `static_ip`, `wifi_ssid` e `wifi_password`. A validação central rejeita qualquer chave, tipo ou valor inválido antes de aplicar; propriedades omitidas permanecem inalteradas. Depois da validação são executados os efeitos de runtime e a persistência é enfileirada pelo próprio `set_config()`.

Para a estrutura aninhada apresentada, os campos locais mapeáveis são `reader.txPower` (potência configurada nas antenas), `reader.session`, `reader.inventoryMode` (`EPC_TID`, `EPC` ou `EPC_ONLY`), `app.buzzerEnabled`, `app.readTid` e `app.prefixes` (zero ou um prefixo). Propriedades sem representação local, como `region`, `rssiFilter` e `api`, não alteram a configuração do firmware. Um `inventoryMode` não suportado, múltiplos prefixos ou valores fora dos limites locais rejeitam o job e geram log serial; os demais jobs continuam sendo avaliados.

Para interoperabilidade direta, o servidor pode enviar `data` como patch plano aceito por `#set_config`, incluindo configurações de rede, por exemplo:

```json
{
  "serial_number": "SMTX-0123456789AB",
  "type": "config_reader",
  "data": {
    "session": 1,
    "read_tid": true,
    "antenna_1": { "power": 28 },
    "dhcp_on": true,
    "static_ip": "192.168.10.101"
  }
}
```

Respostas keepalive sem `jobs` são registradas como sem jobs para processar; `jobs` presente mas diferente de array é sinalizado como erro. A serial registra um resumo com total de jobs, `config_reader` encontrados, correspondências pelo serial, aplicados, rejeitados e ignorados. Falhas indicam se vieram do formato do job ou da validação `set_config`.

## Status e logs

- Serial: envie `#get_xgrid_status`; resposta `#XGRID_STATUS:{JSON}`. Logs de transições, falhas e jobs usam o canal `myserial.write()`.
- Antes de cada keepalive, a serial recebe um resumo com rota, usuário, tamanho do payload, quantidade de tags e os estados `connected`, `reading` e `network_connected`. O bearer/token é sempre omitido dos logs.
- Web: `GET /api/v1/xgrid/status` (autenticação web existente) retorna `state`, `connected_as`, `role`, `authenticated`, `last_error`, `last_http_code`, tempo desde o último sucesso/login e quantidade de tags pendentes.
- Nenhuma interface de status retorna token ou senha.

Estados comuns incluem `disabled`, `waiting_network`, `logging_in`, `authenticated`, `connected`, `login_error`, `rejected_role`, `token_invalidated`, `keepalive_error` e `payload_error`.
