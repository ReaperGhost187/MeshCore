#!/usr/bin/env bash
# Build the three shared RAK3401 deployment profiles and copy artifacts to dist/
set -euo pipefail
cd "$(dirname "$0")/.."

PROFILES=(
  everett-companion-rak12500
  david-companion-rak12501
  david-repeater-rak12501
)

COMMIT="$(git rev-parse HEAD)"
BUILT_AT="$(date -u +"%Y-%m-%d %H:%M:%S UTC")"
echo "Building profiles at commit ${COMMIT}"

for env_name in "${PROFILES[@]}"; do
  echo
  echo "=== Building ${env_name} ==="
  pio run -e "${env_name}"

  src=".pio/build/${env_name}"
  dst="dist/${env_name}"
  mkdir -p "${dst}"

  for f in firmware.hex firmware.bin firmware.elf firmware.zip firmware.uf2; do
    if [[ -f "${src}/${f}" ]]; then
      cp -f "${src}/${f}" "${dst}/${f}"
    fi
  done

  cat > "${dst}/BUILD_INFO.txt" <<EOF
profile: ${env_name}
git_commit: ${COMMIT}
built_at: ${BUILT_AT}
pio_command: pio run -e ${env_name}
EOF

  echo "Artifacts -> ${dst}"
done

echo
echo "All profiles built."
find dist -type f -print
