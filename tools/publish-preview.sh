#!/usr/bin/env bash
# Run only on the trusted main branch, after Windows packaging and tests.
set -euo pipefail

repo="repos/$GITHUB_REPOSITORY"
tag=preview
file=VyCast-Windows-x64.zip
release="$GITHUB_SERVER_URL/$GITHUB_REPOSITORY/releases/download/$tag/$file"
marker='<!-- vycast-windows-preview -->'

# Reuse the actual Actions ZIP, including subdirectories. Never execute its contents.
gh api "$repo/actions/artifacts/$ARTIFACT_ID/zip" > "$file"
echo "$ARTIFACT_SHA  $file" | sha256sum -c -
unzip -tq "$file"
unzip -Z1 "$file" > files.txt
for path in VyCast.exe demo.mkv android/scrcpy.exe airplay/bin/uxplay.exe; do
  grep -Fxq "$path" files.txt || { echo "Falta $path"; exit 1; }
done

title="VyCast · Prueba para Windows x64 · #$GITHUB_RUN_NUMBER"
cat > notes.md <<NOTES
$marker
[**Descargar VyCast para Windows x64**]($release)

Extrae el ZIP completo en una carpeta nueva y abre **VyCast.exe**.
Conserva las carpetas android y airplay. Esta versión de prueba se actualiza automáticamente.

[Compilación y pruebas]($GITHUB_SERVER_URL/$GITHUB_REPOSITORY/actions/runs/$GITHUB_RUN_ID) · [Código fuente]($GITHUB_SERVER_URL/$GITHUB_REPOSITORY/commit/$GITHUB_SHA)

SHA-256 \`$ARTIFACT_SHA\`
NOTES

if gh api "$repo/releases/tags/$tag" > current.json; then
  # Never modify a stable release or a tag maintained by hand.
  jq -e --arg marker "$marker" '.prerelease and (.body | contains($marker))' current.json >/dev/null
  previous=$(gh api "$repo/git/ref/tags/$tag" --jq .object.sha)
  relation=$(gh api "$repo/compare/$previous...$GITHUB_SHA" --jq .status)
  if [[ "$relation" == behind ]]; then
    echo 'Ya se publicó una compilación posterior.'
    exit 0
  fi
  [[ "$relation" == ahead || "$relation" == identical ]]

  # Stage the new asset before replacing the old one, so a slow upload
  # or interrupted transfer leaves the existing download available.
  temp="candidate-$GITHUB_RUN_ID-$GITHUB_RUN_ATTEMPT.zip"
  mv "$file" "$temp"
  gh release upload "$tag" "$temp"
  assets="$repo/releases/assets"
  new_id=$(gh api "$repo/releases/tags/$tag" | jq -er --arg name "$temp" \
    --arg hash "sha256:$ARTIFACT_SHA" '.assets[] | select(.name == $name and .digest == $hash) | .id')
  old_id=$(jq -r --arg name "$file" '.assets[] | select(.name == $name) | .id' current.json)
  if [[ -n "$old_id" ]]; then
    gh api --silent -X PATCH "$assets/$old_id" -f name="previous-$old_id.zip"
  fi
  if ! gh api --silent -X PATCH "$assets/$new_id" -f name="$file"; then
    if [[ -n "$old_id" ]]; then gh api --silent -X PATCH "$assets/$old_id" -f name="$file"; fi
    exit 1
  fi
  if [[ "$relation" == ahead ]]; then
    gh api --silent -X PATCH "$repo/git/refs/tags/$tag" -f sha="$GITHUB_SHA" -F force=false
  fi
  gh release edit "$tag" --title "$title" --notes-file notes.md --prerelease
  if [[ -n "$old_id" ]]; then gh api --silent -X DELETE "$assets/$old_id"; fi
else
  # Refuse to reuse an existing unrelated tag.
  if gh api --silent "$repo/git/ref/tags/$tag"; then exit 1; fi
  gh release create "$tag" "$file" --target "$GITHUB_SHA" --prerelease \
    --title "$title" --notes-file notes.md
fi

gh api "$repo/releases/tags/$tag" | jq -e --arg url "$release" --arg hash "sha256:$ARTIFACT_SHA" \
  '.prerelease and (.draft == false) and any(.assets[]; .browser_download_url == $url and .digest == $hash)' >/dev/null
echo "[Descargar VyCast para Windows x64]($release)" >> "$GITHUB_STEP_SUMMARY"
