# SPDX-FileCopyrightText: 2026 KIM Hyunjae
# SPDX-License-Identifier: AGPL-3.0-or-later
{ pkgs, ... }:
{
  packages = [
    pkgs.biome
    pkgs.cocogitto
    pkgs.deadnix
    pkgs.libxml2
    pkgs.nixf-diagnose
    pkgs.nixfmt
    pkgs.prek
    pkgs.python3Packages.pre-commit-hooks
    pkgs.reuse
    pkgs.rumdl
    pkgs.rustfmt
    pkgs.shellcheck
    pkgs.shellharden
    pkgs.shfmt
    pkgs.statix
    pkgs.taplo
    pkgs.treefmt
    pkgs.typos
    pkgs.yamlfmt
  ];

  enterShell = # sh
    ''
      prek install --force --quiet
    '';

  tasks = {
    "ci:repo:format" = {
      description = "Check repository formatting";
      before = [ "ci:lint" ];
      exec = "treefmt --ci";
    };

    "ci:repo:git-hooks" = {
      description = "Run repository git hooks against all tracked files";
      before = [ "ci:lint" ];
      exec = "prek run --all-files";
    };
  };
}
