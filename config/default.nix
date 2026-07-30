{ pkgs ? import <nixpkgs> {}
, firmware ? import ../src {}
}:

let
  config = ./.;
  common = {
    keymap = "${config}/go60.keymap";
    extraModules = [ ../modules/battery-color ];
  };
  go60_left = firmware.zmk.override (common // {
    board = "go60_lh";
    kconfig = "${config}/go60.conf;${config}/go60_lh.conf";
  });
  go60_right = firmware.zmk.override (common // {
    board = "go60_rh";
    kconfig = "${config}/go60.conf";
  });
in firmware.combine_uf2 go60_left go60_right "go60"
