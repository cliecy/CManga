{ pkgs ? import <nixpkgs> {} }:

pkgs.mkShell {
  name = "cmanga-linux";
  packages = with pkgs; [
    flutter
    clang
    cmake
    ninja
    pkg-config
    python3
    git
    unzip
  ];

  buildInputs = with pkgs; [
    gtk3
    webkitgtk_4_1
    vulkan-loader
    xz
  ];

  CC = "clang";
  CXX = "clang++";
}
