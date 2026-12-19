#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/helpers.h"
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <WiFi.h>

// ==================== Forward declarations for connectivity ====================
extern bool eth_connected;
extern bool wifi_connected;
extern bool btConnected;
// Cached Ethernet IP updated by connection callbacks.
extern String eth_ip;

// Returns true when any network connection is active.
// When check_bt == false: ETH || WIFI
// When check_bt == true : ETH || WIFI || BT
bool is_connected(bool check_bt = false)
{
    if (check_bt)
        return eth_connected || wifi_connected || btConnected;
    return eth_connected || wifi_connected;
}

String get_connected_ip()
{
    if (eth_connected)
        return eth_ip;
    if (wifi_connected)
        return WiFi.localIP().toString();
    return "";
}

String get_esp_name()
{
    uint64_t chipid = ESP.getEfuseMac();
    char id_str[13];
    sprintf(id_str, "%012llX", chipid);
    return "SMTX-" + String(id_str);
}

String get_bt_mac()
{
    BLEAddress address = BLEDevice::getAddress();
    return String(address.toString().c_str());
}

bool validateHex(String s, int expectedLength)
{
    if (s.length() != expectedLength)
        return false;
    for (unsigned int i = 0; i < s.length(); i++)
    {
        char c = s.charAt(i);
        if (!((c >= '0' && c <= '9') ||
              (c >= 'a' && c <= 'f') ||
              (c >= 'A' && c <= 'F')))
            return false;
    }
    return true;
}

static bool isUnsignedNumber(const String &value)
{
    if (value.length() == 0)
        return false;

    unsigned long parsed = 0;
    for (unsigned int i = 0; i < value.length(); i++)
    {
        const char c = value.charAt(i);
        if (c < '0' || c > '9')
            return false;
        parsed = parsed * 10 + (unsigned long)(c - '0');
        if (parsed > 65535UL)
            return false;
    }

    return true;
}

String get_renner_sku(String epc)
{
    if (epc.length() < 16)
        return "";
    String hex_epc = epc.substring(4, 16);
    unsigned long long decimal_value = strtoull(hex_epc.c_str(), NULL, 16);
    return String(decimal_value);
}

String normalize_simple_send_format(const String &raw_format)
{
    String format = raw_format;
    format.trim();
    format.toLowerCase();

    if (format.length() == 0)
        return "";

    if (format == "renner")
        return "renner";

    if (format == "rchlo")
        format = "3;14";

    const int separator_pos = format.indexOf(';');
    if (separator_pos <= 0 || separator_pos >= (int)format.length() - 1)
        return "";

    String start_str = format.substring(0, separator_pos);
    String end_str = format.substring(separator_pos + 1);
    start_str.trim();
    end_str.trim();

    if (!isUnsignedNumber(start_str) || !isUnsignedNumber(end_str))
        return "";

    const int start_idx = start_str.toInt();
    const int end_idx = end_str.toInt();
    if (start_idx < 0 || end_idx <= start_idx)
        return "";

    return String(start_idx) + ";" + String(end_idx);
}

String format_simple_send_epc(const String &epc, const String &raw_format)
{
    String format = raw_format;
    format.trim();

    if (format.length() == 0)
        return epc;

    const String normalized = normalize_simple_send_format(format);
    if (normalized.length() == 0)
        return "";

    if (normalized == "renner")
        return get_renner_sku(epc);

    const int separator_pos = normalized.indexOf(';');
    const int start_idx = normalized.substring(0, separator_pos).toInt();
    const int end_idx = normalized.substring(separator_pos + 1).toInt();

    if (start_idx < 0 || end_idx <= start_idx)
        return "";
    if (end_idx > (int)epc.length())
        return "";

    return epc.substring(start_idx, end_idx);
}

// receive a String and convert it to a byte array
byte *to_bytes(String str)
{
    const int len = str.length() / 2;
    byte *bytes = new byte[len];
    for (int i = 0; i < len; i++)
    {
        String byteStr = str.substring(i * 2, i * 2 + 2);
        bytes[i] = (byte)strtoul(byteStr.c_str(), NULL, 16);
    }
    return bytes;
}

// ==================== RF mode (profile) do leitor ====================
// Perfis validos para o comando 0x7F (formato 2, 16 bits) conforme o manual do modulo.
struct RfModeInfo
{
    uint16_t id;
    const char *desc; // PR-ASK/DSB, Tari (tempo de simbolo do leitor), LF (frequencia do link de retorno), codificacao da tag
};
static const RfModeInfo RF_MODE_TABLE[] = {
    {1, "PR-ASK Tari 7.5us LF640kHz Miller2"},
    {3, "PR-ASK Tari 20us LF320kHz Miller2"},
    {5, "PR-ASK Tari 20us LF320kHz Miller4 (padrao)"},
    {7, "PR-ASK Tari 20us LF250kHz Miller4"},
    {11, "PR-ASK Tari 7.5us LF640kHz FM0"},
    {12, "PR-ASK Tari 15us LF320kHz Miller2"},
    {13, "PR-ASK Tari 20us LF160kHz Miller8"},
    {15, "PR-ASK Tari 7.5us LF640kHz Miller4"},
    {102, "PR-ASK Tari 7.5us LF640kHz FM0"},
    {103, "DSB-ASK Tari 6.25us LF640kHz FM0"},
    {104, "DSB-ASK Tari 6.25us LF320kHz FM0"},
    {120, "DSB-ASK Tari 6.25us LF640kHz Miller2"},
    {123, "PR-ASK Tari 20us LF320kHz Miller2"},
    {124, "PR-ASK Tari 7.5us LF640kHz Miller2"},
    {125, "PR-ASK Tari 15us LF320kHz Miller2"},
    {126, "PR-ASK PIE1.5 Tari 12.5us LF320kHz Miller2"},
    {141, "PR-ASK Tari 20us LF320kHz Miller4"},
    {146, "PR-ASK Tari 20us LF250kHz Miller4"},
    {147, "PR-ASK Tari 7.5us LF640kHz Miller4"},
    {148, "PR-ASK PIE1.5 Tari 7.5us LF640kHz Miller4"},
    {185, "PR-ASK Tari 20us LF160kHz Miller8"},
    {202, "PR-ASK Tari 15us LF426kHz FM0"},
    {203, "PR-ASK PIE1.5 Tari 12.5us LF426kHz FM0"},
    {205, "PR-ASK Tari 20us LF50kHz FM0"},
    {222, "PR-ASK Tari 20us LF320kHz Miller2"},
    {223, "PR-ASK Tari 15us LF320kHz Miller2"},
    {224, "PR-ASK PIE1.5 Tari 12.5us LF320kHz Miller2"},
    {225, "PR-ASK Tari 15us LF426kHz Miller2"},
    {226, "PR-ASK PIE1.5 Tari 12.5us LF426kHz Miller2"},
    {241, "PR-ASK Tari 20us LF320kHz Miller4"},
    {244, "PR-ASK Tari 20us LF250kHz Miller4"},
    {285, "PR-ASK Tari 20us LF160kHz Miller8"},
    {302, "PR-ASK Tari 7.5us LF640kHz FM0"},
    {323, "PR-ASK Tari 7.5us LF640kHz Miller2"},
    {324, "PR-ASK Tari 20us LF320kHz Miller2"},
    {325, "PR-ASK Tari 15us LF320kHz Miller2"},
    {326, "PR-ASK PIE1.5 Tari 12.5us LF320kHz Miller2"},
    {342, "PR-ASK Tari 20us LF320kHz Miller4"},
    {343, "PR-ASK Tari 20us LF250kHz Miller4"},
    {344, "PR-ASK Tari 7.5us LF640kHz Miller4"},
    {345, "PR-ASK PIE1.5 Tari 7.5us LF640kHz Miller4"},
    {382, "PR-ASK Tari 20us LF160kHz Miller8"},
    {4123, "PR-ASK Tari 20us LF320kHz PSK2"},
    {4124, "PR-ASK Tari 7.5us LF640kHz BPSK2"},
    {4141, "PR-ASK Tari 20us LF320kHz BPSK4"},
    {4146, "PR-ASK Tari 20us LF250kHz BPSK4"},
    {4148, "PR-ASK PIE1.5 Tari 7.5us LF640kHz BPSK4"},
    {4185, "PR-ASK Tari 20us LF160kHz BPSK8"},
    {5123, "PR-ASK Tari 20us LF320kHz Miller+BPSK2"},
    {5124, "PR-ASK Tari 7.5us LF640kHz Miller+BPSK2"},
    {5141, "PR-ASK Tari 20us LF320kHz Miller+BPSK4"},
    {5146, "PR-ASK Tari 20us LF250kHz Miller+BPSK4"},
    {5148, "PR-ASK PIE1.5 Tari 7.5us LF640kHz Miller+BPSK4"},
    {5185, "PR-ASK Tari 20us LF160kHz Miller+BPSK8"}};
static const int RF_MODE_COUNT = sizeof(RF_MODE_TABLE) / sizeof(RF_MODE_TABLE[0]);
static const uint16_t RF_MODE_DEFAULT = 5;

bool rf_mode_is_valid(long mode)
{
    for (int i = 0; i < RF_MODE_COUNT; i++)
    {
        if ((long)RF_MODE_TABLE[i].id == mode)
            return true;
    }
    return false;
}

// Aceita "on"/"true"/"1" e "off"/"false"/"0". Retorna false se o texto for invalido.
bool parse_on_off(String text, bool &value)
{
    text.trim();
    text.toLowerCase();
    if (text == "on" || text == "true" || text == "1")
    {
        value = true;
        return true;
    }
    if (text == "off" || text == "false" || text == "0")
    {
        value = false;
        return true;
    }
    return false;
}

// Valida string numerica decimal sem sinal (ex.: "12").
bool is_decimal_string(const String &text)
{
    if (text.length() == 0 || text.length() > 6)
        return false;
    for (unsigned int i = 0; i < text.length(); i++)
    {
        if (text.charAt(i) < '0' || text.charAt(i) > '9')
            return false;
    }
    return true;
}

// Mascara de selecao do inventario. Formato: "off", "<mem>;<hex>" ou "<mem>;<addr_bits>;<hex>".
//   mem: epc | tid | user (ou 1 | 2 | 3). hex: 1..31 bytes; o tamanho da mascara em bits e calculado
//   a partir do hex (4 bits por caractere, enviado ao modulo em reader_read_commands.h).
//   addr em bits (0..16383). Se omitido: epc = 32 (apos CRC16 + PC), tid/user = 0.
// Exemplos: "epc;e280" ou "epc;32;e280" selecionam tags cujo EPC comeca com E280;
//           "tid;e2801170" seleciona tags cujo TID comeca com E2801170.
bool parse_inventory_mask(String text, byte &mem, uint16_t &addr, String &data)
{
    text.trim();
    text.toLowerCase();
    if (text == "off" || text == "0" || text.length() == 0)
    {
        mem = 0;
        addr = 0;
        data = "";
        return true;
    }

    const int p1 = text.indexOf(';');
    if (p1 < 0)
        return false;
    const int p2 = text.indexOf(';', p1 + 1);
    const bool has_addr = (p2 >= 0);

    const String mem_text = text.substring(0, p1);
    const String addr_text = has_addr ? text.substring(p1 + 1, p2) : String("");
    const String hex_text = has_addr ? text.substring(p2 + 1) : text.substring(p1 + 1);

    byte parsed_mem = 0;
    if (mem_text == "epc" || mem_text == "1")
        parsed_mem = 1;
    else if (mem_text == "tid" || mem_text == "2")
        parsed_mem = 2;
    else if (mem_text == "user" || mem_text == "3")
        parsed_mem = 3;
    else
        return false;

    long parsed_addr = (parsed_mem == 1) ? 32 : 0;
    if (has_addr)
    {
        if (!is_decimal_string(addr_text))
            return false;
        parsed_addr = addr_text.toInt();
    }
    if (parsed_addr < 0 || parsed_addr > 16383)
        return false;

    if (hex_text.length() < 2 || hex_text.length() > 62 || (hex_text.length() % 2) != 0 || !validateHex(hex_text, hex_text.length()))
        return false;

    mem = parsed_mem;
    addr = (uint16_t)parsed_addr;
    data = hex_text;
    return true;
}

// Texto da mascara no mesmo formato aceito por parse_inventory_mask().
String inventory_mask_to_string(byte mem, uint16_t addr, const String &data)
{
    if (mem == 0 || data.length() == 0)
        return "off";
    const char *names[] = {"", "epc", "tid", "user"};
    return String(names[mem & 0x03]) + ";" + String(addr) + ";" + data;
}
