{ pkgs ? import <nixpkgs> {}
, firmware ? import ../src {}
}:

let
  config = ./.;
  common = {
    extraModules = [ ../modules/rgb ];
  };
  go60_left = firmware.zmk.override (common // {
    board = "go60_lh";
    keymap = "${config}/go60_lh.keymap";
    kconfig = "${config}/go60.conf;${config}/go60_lh.conf";
  });
  go60_right = firmware.zmk.override (common // {
    board = "go60_rh";
    keymap = "${config}/go60_rh.keymap";
    kconfig = "${config}/go60.conf;${config}/go60_rh.conf";
  });
in firmware.combine_uf2 go60_left go60_right "go60"
