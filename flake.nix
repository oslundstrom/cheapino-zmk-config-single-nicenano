{
  description = "Flashing tools for the Cheapino wireless split (nRF52840 USB-A dongle)";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs = { self, nixpkgs }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs {
        inherit system;
        # Nordic's nrfutil (and its nrfutil-* parts) is unfree; allow only those.
        config.allowUnfreePredicate = pkg: nixpkgs.lib.hasPrefix "nrfutil" (nixpkgs.lib.getName pkg);
      };
      # nixpkgs' nrfutil hard-depends on the unfree SEGGER J-Link library, which is
      # only needed for SWD debug probes. USB DFU to the dongle doesn't use it, so
      # substitute an empty stub instead of accepting the SEGGER license.
      jlink-stub = pkgs.runCommand "segger-jlink-stub" { } "mkdir -p $out/lib";
      # (withExtensions would re-call the unmodified package, so pass both via override.)
      nrfutil = pkgs.nrfutil.override {
        segger-jlink-headless = jlink-stub;
        extensions = [
          "nrfutil-nrf5sdk-tools" # pkg generate + dfu usb-serial (PCA10059 open bootloader)
          "nrfutil-device"        # device list / info
        ];
      };

      # Flash a ZMK .hex onto the PCA10059 via its stock Nordic open bootloader.
      flash-dongle = pkgs.writeShellApplication {
        name = "flash-dongle";
        runtimeInputs = [ nrfutil pkgs.coreutils ];
        text = ''
          if [ $# -lt 1 ]; then
            echo "usage: flash-dongle <firmware.hex> [serial-port]" >&2
            echo "Put the dongle in DFU mode first: press the sideways RESET button (red LED pulses)." >&2
            exit 1
          fi
          hex=$1
          port=''${2:-}
          if [ -z "$port" ]; then
            port=$(readlink -f /dev/serial/by-id/*Open_DFU_Bootloader* 2>/dev/null | head -n1 || true)
          fi
          if [ -z "$port" ]; then
            echo "No 'Open DFU Bootloader' serial port found. Press the dongle's RESET button and retry," >&2
            echo "or pass the port explicitly, e.g. flash-dongle fw.hex /dev/ttyACM0" >&2
            exit 1
          fi
          tmp=$(mktemp -d)
          trap 'rm -rf "$tmp"' EXIT
          nrfutil nrf5sdk-tools pkg generate --hw-version 52 --sd-req 0x00 \
            --application "$hex" --application-version 1 "$tmp/dfu.zip"
          nrfutil nrf5sdk-tools dfu usb-serial -pkg "$tmp/dfu.zip" -p "$port"
        '';
      };

      # Download CI firmware and flash left/right/dongle (1200-baud touch → bootloader).
      cheapino-flash = pkgs.writeShellApplication {
        name = "cheapino-flash";
        runtimeInputs = [ flash-dongle pkgs.gh pkgs.coreutils pkgs.gnugrep pkgs.gnused
                          pkgs.util-linux pkgs.systemd ];
        # udisksctl is taken from the system PATH (NixOS: services.udisks2).
        text = ''
          export CHEAPINO_DEVICES="''${CHEAPINO_DEVICES:-${./scripts/devices.env}}"
          exec bash ${./scripts/cheapino-flash} "$@"
        '';
      };
    in
    {
      packages.${system} = { inherit nrfutil flash-dongle cheapino-flash; };

      devShells.${system}.default = pkgs.mkShell {
        packages = [ nrfutil flash-dongle cheapino-flash ];
      };
    };
}
