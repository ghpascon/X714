#!/usr/bin/env bash
set -Eeuo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)"
REPO_ROOT="$(cd -- "$SCRIPT_DIR/.." && pwd -P)"
CONFIG_FILE="$SCRIPT_DIR/build_config.json"
VERBOSE=1
BUILD_ONLY=0
STAGING_DIR=""
START_TIME="$(date +%s)"
BUILD_COMPLETE=0

log() {
    printf '[%s] [%s] %s\n' "$(date '+%H:%M:%S')" "$1" "$2"
}

fail() {
    log "ERRO" "$*" >&2
    exit 1
}

cleanup() {
    local status=$?
    if [[ -n "${STAGING_DIR:-}" ]]; then
        rm -rf -- "$STAGING_DIR"
    fi
    if (( status != 0 )); then
        if (( BUILD_COMPLETE )); then
            log "ERRO" "Uploader terminou com código $status." >&2
        else
            log "ERRO" "Build interrompido (código $status); os destinos anteriores foram mantidos ou restaurados." >&2
        fi
    fi
}
trap cleanup EXIT

for arg in "$@"; do
    case "$arg" in
        -v|--verbose) VERBOSE=1 ;;
        -q|--quiet) VERBOSE=0 ;;
        --build-only) BUILD_ONLY=1 ;;
        -h|--help)
            printf 'Uso: %s [--verbose|-v|--quiet|-q] [--build-only]\n' "${0##*/}"
            printf '  --verbose, -v  Mostra detalhes internos da compilação Arduino (padrão).\n'
            printf '  --quiet, -q    Desativa os detalhes internos do Arduino CLI.\n'
            printf '  --build-only   Compila e prepara os artefatos, sem iniciar o uploader.\n'
            exit 0
            ;;
        *) fail "Opção desconhecida: $arg (use --help para ver as opções)" ;;
    esac
done

log "INFO" "Iniciando build do X714$([[ "$VERBOSE" == 1 ]] && printf ' (modo verbose)')..."
log "INFO" "Validando configuração e ferramentas necessárias."

for command_name in jq awk realpath mktemp date; do
    command -v "$command_name" >/dev/null 2>&1 || fail "Comando necessário não encontrado: $command_name"
done

[[ -f "$CONFIG_FILE" ]] || fail "Configuração não encontrada: $CONFIG_FILE"
jq -e 'type == "object"' "$CONFIG_FILE" >/dev/null || fail "JSON inválido em $CONFIG_FILE"

config_string() {
    jq -er "$1 | strings | select(length > 0)" "$CONFIG_FILE" || fail "Campo ausente ou inválido no config: $1"
}

resolve_path() {
    local value="$1"
    case "$value" in
        "~/"*) value="$HOME/${value#~/}" ;;
        /*) ;;
        *) value="$REPO_ROOT/$value" ;;
    esac
    realpath -m "$value"
}

ARDUINO_CLI="${ARDUINO_CLI:-$(resolve_path "$(config_string '.arduino_cli')")}"
ARDUINO_CLI_CONFIG="${ARDUINO_CLI_CONFIG:-$(resolve_path "$(config_string '.arduino_cli_config')")}"
CORE_ID="$(config_string '.arduino_core')"
CORE_VERSION="$(config_string '.arduino_core_version')"
FQBN="$(config_string '.fqbn')"
SKETCH="$(resolve_path "$(config_string '.sketch')")"
BUILD_OUTPUT="$(resolve_path "$(config_string '.build_output')")"
DATA_SOURCE="$(resolve_path "$(config_string '.data_source')")"
UPLOADER_DATA="$(resolve_path "$(config_string '.uploader_data')")"
UPLOADER_DIR="$(dirname -- "$UPLOADER_DATA")"
UPLOADER_MAIN="$UPLOADER_DIR/main"

[[ -x "$ARDUINO_CLI" ]] || fail "Arduino CLI não executável: $ARDUINO_CLI"
[[ -f "$ARDUINO_CLI_CONFIG" ]] || fail "Configuração do Arduino CLI não encontrada: $ARDUINO_CLI_CONFIG"
[[ -e "$SKETCH" ]] || fail "Sketch não encontrado: $SKETCH"
[[ -d "$DATA_SOURCE" ]] || fail "Pasta de dados não encontrada: $DATA_SOURCE"
[[ -x "$UPLOADER_MAIN" ]] || fail "Uploader não encontrado ou não executável: $UPLOADER_MAIN"
[[ "$BUILD_OUTPUT" != "$REPO_ROOT" && "$UPLOADER_DATA" != "$REPO_ROOT" ]] || fail "Destino inseguro: não pode ser a raiz do projeto"
[[ "$BUILD_OUTPUT" != "$UPLOADER_DATA" ]] || fail "Os destinos do build e dos dados não podem ser iguais"

installed_core_version="$("$ARDUINO_CLI" core list --config-file "$ARDUINO_CLI_CONFIG" | awk -v id="$CORE_ID" 'NR > 1 && $1 == id { print $2; exit }')"
[[ -n "$installed_core_version" ]] || fail "Core $CORE_ID não está instalado no Arduino IDE"
[[ "$installed_core_version" == "$CORE_VERSION" ]] || fail "Versão do core $CORE_ID divergente: config=$CORE_VERSION, instalado=$installed_core_version"
log "INFO" "Core $CORE_ID versão $installed_core_version confirmado."

BUILD_PARENT="$(dirname -- "$BUILD_OUTPUT")"
DATA_PARENT="$(dirname -- "$UPLOADER_DATA")"
[[ "$BUILD_PARENT" == "$DATA_PARENT" ]] || fail "Build e dados precisam estar no mesmo diretório pai para a substituição segura"
mkdir -p "$BUILD_PARENT"
STAGING_DIR="$(mktemp -d "$BUILD_PARENT/.build-stage.XXXXXX")"

BUILD_DIR="$STAGING_DIR/bin_files"
STAGED_DATA="$STAGING_DIR/data"
mkdir -p "$BUILD_DIR"

if (( VERBOSE )); then
    log "DEBUG" "Arduino CLI: $ARDUINO_CLI"
    log "DEBUG" "FQBN: $FQBN"
    log "DEBUG" "Pasta temporária do build: $BUILD_DIR"
fi

compile_args=(
    --config-file "$ARDUINO_CLI_CONFIG"
    --fqbn "$FQBN"
    --build-path "$BUILD_DIR"
)
if (( VERBOSE )); then
    compile_args+=(--verbose)
fi

log "INFO" "Compilando sketch com Arduino CLI (core $installed_core_version)..."
"$ARDUINO_CLI" compile "${compile_args[@]}" "$SKETCH"
log "INFO" "Compilação concluída; verificando artefatos do firmware."

if ! find "$BUILD_DIR" -maxdepth 1 -type f -name '*.merged.bin' -print -quit | grep -q .; then
    fail "A compilação não gerou o firmware *.merged.bin; os destinos existentes foram preservados"
fi

log "INFO" "Preparando cópia de $DATA_SOURCE para o UPLOADER."
cp -a -- "$DATA_SOURCE" "$STAGED_DATA"

OLD_BUILD="$STAGING_DIR/old-bin_files"
OLD_DATA="$STAGING_DIR/old-data"
had_old_build=0
had_old_data=0
new_build_installed=0

restore_previous() {
    if (( new_build_installed )); then
        rm -rf -- "$BUILD_OUTPUT"
    fi
    if (( had_old_build )); then
        mv -- "$OLD_BUILD" "$BUILD_OUTPUT"
    fi
    if (( had_old_data )); then
        mv -- "$OLD_DATA" "$UPLOADER_DATA"
    fi
}

if [[ -e "$BUILD_OUTPUT" || -L "$BUILD_OUTPUT" ]]; then
    log "INFO" "Guardando temporariamente os artefatos antigos."
    mv -- "$BUILD_OUTPUT" "$OLD_BUILD" || fail "Não foi possível guardar temporariamente $BUILD_OUTPUT"
    had_old_build=1
fi
if [[ -e "$UPLOADER_DATA" || -L "$UPLOADER_DATA" ]]; then
    if ! mv -- "$UPLOADER_DATA" "$OLD_DATA"; then
        (( had_old_build )) && mv -- "$OLD_BUILD" "$BUILD_OUTPUT"
        fail "Não foi possível guardar temporariamente $UPLOADER_DATA"
    fi
    had_old_data=1
fi

if ! mv -- "$BUILD_DIR" "$BUILD_OUTPUT"; then
    restore_previous
    fail "Não foi possível instalar os artefatos compilados em $BUILD_OUTPUT"
fi
new_build_installed=1
if ! mv -- "$STAGED_DATA" "$UPLOADER_DATA"; then
    restore_previous
    fail "Não foi possível instalar os dados em $UPLOADER_DATA; os destinos anteriores foram restaurados"
fi

artifact_count="$(find "$BUILD_OUTPUT" -maxdepth 1 -type f | wc -l)"
data_file_count="$(find "$UPLOADER_DATA" -type f | wc -l)"
elapsed_seconds=$(( $(date +%s) - START_TIME ))
log "OK" "Build concluído: $artifact_count arquivos em $BUILD_OUTPUT."
log "OK" "Pasta de dados sincronizada: $data_file_count arquivos em $UPLOADER_DATA."
log "OK" "Tempo total: ${elapsed_seconds}s."
BUILD_COMPLETE=1

if (( BUILD_ONLY )); then
    log "OK" "Modo build-only: uploader não iniciado."
    exit 0
fi

log "INFO" "Entrando em $UPLOADER_DIR para iniciar o uploader..."
pushd "$UPLOADER_DIR" >/dev/null
uploader_status=0
if ./main; then
    :
else
    uploader_status=$?
fi
popd >/dev/null

if (( uploader_status != 0 )); then
    exit "$uploader_status"
fi
log "OK" "Uploader finalizado; diretório original restaurado."
