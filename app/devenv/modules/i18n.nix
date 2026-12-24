# SPDX-FileCopyrightText: 2026 KIM Hyunjae
# SPDX-License-Identifier: AGPL-3.0-or-later
{
  pkgs,
  lib,
  kiriviewApp,
  ...
}:
let
  appRoot = lib.escapeShellArg kiriviewApp.appRoot;
  i18nScriptPackages = with pkgs; [
    coreutils
    diffutils
    findutils
    gettext
    gnused
  ];
  i18nScript =
    mode: # sh
    ''
      set -euo pipefail

      if (($# > 0)); then
          printf 'Usage: %s\n' "$0" >&2
          exit 2
      fi

      readonly domain="kiriview"
      readonly mode=${lib.escapeShellArg mode}
      repo_root=${appRoot}
      readonly repo_root
      mapfile -t application_id_values < <(
          sed -e '/^[[:space:]]*#/d' -e '/^[[:space:]]*$/d' "$repo_root/application-id.txt"
      )
      if ((''${#application_id_values[@]} != 1)); then
          printf 'application-id.txt must declare exactly one application ID.\n' >&2
          exit 1
      fi
      readonly desktop_id="''${application_id_values[0]}"
      pot_file="$repo_root/po/$domain.pot"
      readonly pot_file

      po_with_default_header() {
          local po_file="$1"
          local output_file="$2"
          local language="$3"

          if grep -qx 'msgid ""' "$po_file"; then
              cp "$po_file" "$output_file"
              return
          fi

          {
              printf 'msgid ""\n'
              printf 'msgstr ""\n'
              printf '"Project-Id-Version: KiriView 0.1.0\\n"\n'
              printf '"Report-Msgid-Bugs-To: https://github.com/hnjae/kiriview/issues\\n"\n'
              printf '"PO-Revision-Date: 2026-01-01 00:00+0000\\n"\n'
              printf '"Last-Translator: KiriView contributors\\n"\n'
              printf '"Language-Team: \\n"\n'
              printf '"Language: %s\\n"\n' "$language"
              printf '"MIME-Version: 1.0\\n"\n'
              printf '"Content-Type: text/plain; charset=UTF-8\\n"\n'
              printf '"Content-Transfer-Encoding: 8bit\\n"\n'
              printf '\n'
              cat "$po_file"
          } >"$output_file"
      }

      if [[ $mode == "check" ]]; then
          check_tmp_dir="$(mktemp -d)"
          trap 'rm -rf "$check_tmp_dir"' EXIT

          shopt -s nullglob
          for po_file in "$repo_root"/po/*/"$domain.po"; do
              language="$(basename "$(dirname "$po_file")")"
              checked_po="$check_tmp_dir/$language.po"
              po_with_default_header "$po_file" "$checked_po" "$language"
              msgfmt --check --check-format --output-file=/dev/null "$checked_po"
          done

          fixture_po="$repo_root/tests/fixtures/i18n/ko/$domain.po"
          checked_fixture_po="$check_tmp_dir/fixture-ko.po"
          generated_desktop="$check_tmp_dir/$desktop_id.desktop"
          po_with_default_header "$fixture_po" "$checked_fixture_po" ko
          msgfmt \
              --desktop \
              --locale=ko \
              --keyword=Name \
              --keyword=GenericName \
              --template "$repo_root/$desktop_id.desktop" \
              --output-file "$generated_desktop" \
              "$checked_fixture_po"
          if ! grep -Fqx 'GenericName[ko]=__kiriview_test_generic_name__' "$generated_desktop"; then
              printf 'Desktop translation fixture did not generate expected Korean GenericName.\n' >&2
              exit 1
          fi
          exit 0
      fi

      tmp_dir="$(mktemp -d)"
      trap 'rm -rf "$tmp_dir"' EXIT

      generated_pot="$tmp_dir/$domain.pot"
      mkdir -p "$repo_root/po" "$tmp_dir/src/qml"

      mapfile -d "" cpp_files < <(
          cd "$repo_root"
          find src -type f \( -name "*.cpp" -o -name "*.h" \) -print0 | sort -z
      )

      mapfile -d "" qml_files < <(
          cd "$repo_root"
          find src/qml -type f -name "*.qml" -print0 | sort -z
      )

      qml_temp_files=()
      for qml_file in "''${qml_files[@]}"; do
          temp_file="$tmp_dir/$qml_file"
          mkdir -p "$(dirname "$temp_file")"
          sed 's/KI18n\.//g' "$repo_root/$qml_file" >"$temp_file"
          qml_temp_files+=("$qml_file")
      done

      xgettext_common=(
          --from-code=UTF-8
          --force-po
          --foreign-user
          --package-name=KiriView
          --package-version=0.1.0
          --copyright-holder="KIM Hyunjae"
          --msgid-bugs-address=https://github.com/hnjae/kiriview/issues
          --add-location=file
      )

      xgettext \
          "''${xgettext_common[@]}" \
          --language=C++ \
          --kde \
          --keyword=i18n \
          --keyword=i18nc:1c,2 \
          --keyword=ki18n \
          --keyword=ki18nc:1c,2 \
          --keyword=kli18n \
          --keyword=kli18nc:1c,2 \
          --output="$generated_pot" \
          --directory="$repo_root" \
          "''${cpp_files[@]}"

      xgettext \
          "''${xgettext_common[@]}" \
          --join-existing \
          --language=JavaScript \
          --keyword=i18n \
          --keyword=i18nc:1c,2 \
          --keyword=i18np:1,2 \
          --keyword=i18ncp:1c,2,3 \
          --keyword=xi18n \
          --keyword=xi18nc:1c,2 \
          --output="$generated_pot" \
          --directory="$tmp_dir" \
          "''${qml_temp_files[@]}"

      xgettext \
          "''${xgettext_common[@]}" \
          --join-existing \
          --language=Desktop \
          --keyword=Name \
          --keyword=GenericName \
          --output="$generated_pot" \
          --directory="$repo_root" \
          "$desktop_id.desktop"

      sed -i \
          's/^"POT-Creation-Date: .*\\n"$/"POT-Creation-Date: 2026-01-01 00:00+0000\\n"/' \
          "$generated_pot"

      spdx_pot="$tmp_dir/spdx-$domain.pot"
      {
          printf '# SPDX-FileCopyrightText%s 2026 KIM Hyunjae\n' ':'
          printf '# SPDX-License-Identifier%s AGPL-3.0-or-later\n' ':'
          cat "$generated_pot"
      } >"$spdx_pot"
      mv "$spdx_pot" "$generated_pot"

      if [[ $mode == "pot-check" ]]; then
          if ! diff -u "$pot_file" "$generated_pot"; then
              printf 'po/%s.pot is out of date; run just i18n-update.\n' "$domain" >&2
              exit 1
          fi
          exit 0
      fi

      cp "$generated_pot" "$pot_file"

      shopt -s nullglob
      for po_file in "$repo_root"/po/*/"$domain.po"; do
          language="$(basename "$(dirname "$po_file")")"
          merge_po="$tmp_dir/$language.po"

          po_with_default_header "$po_file" "$merge_po" "$language"
          msgmerge --quiet --update --backup=off "$merge_po" "$pot_file"
          cp "$merge_po" "$po_file"
      done
    '';
  mkI18nScript = mode: description: {
    inherit description;
    packages = i18nScriptPackages;
    exec = i18nScript mode;
  };
in
{
  scripts = {
    "kiriview-check-translations" = mkI18nScript "check" "Check KiriView translation catalog syntax";
    "kiriview-check-translation-pot" =
      mkI18nScript "pot-check" "Check that po/kiriview.pot matches source strings";
    "kiriview-update-translations" = mkI18nScript "update" "Update KiriView translation catalogs";
  };

  tasks = {
    "ci:app:i18n:check" = {
      description = "Check translation catalog syntax";
      exec = # sh
        ''
          kiriview-check-translations
        '';
    };

    "ci:app:i18n:pot-check" = {
      description = "Check that po/kiriview.pot matches source strings";
      exec = # sh
        ''
          kiriview-check-translation-pot
        '';
    };
  };
}
