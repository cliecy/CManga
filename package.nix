{ lib, stdenv, fetchurl, unzip, autoPatchelfHook, wrapGAppsHook3,
  gtk3, webkitgtk_4_1, vulkan-loader, libepoxy, fontconfig, zlib }:

stdenv.mkDerivation (finalAttrs: {
  pname = "cmanga";
  version = "3.0.1";
  src = fetchurl {
    url = "https://github.com/cliecy/CManga/releases/download/cmanga-v${finalAttrs.version}/cmanga-linux-${finalAttrs.version}.zip";
    hash = "sha256-4JRqlgcsfYdqiOvE7DYwDiPRqdUPaj/Kfl9nSkwL2iM=";
  };

  sourceRoot = "bundle";
  nativeBuildInputs = [ unzip autoPatchelfHook wrapGAppsHook3 ];
  buildInputs = [ gtk3 webkitgtk_4_1 libepoxy fontconfig zlib stdenv.cc.cc.lib ];
  runtimeDependencies = [ vulkan-loader ];
  dontBuild = true;

  installPhase = ''
    runHook preInstall
    mkdir -p "$out/libexec/cmanga" "$out/bin"
    cp -r cmanga data lib "$out/libexec/cmanga/"
    chmod +x "$out/libexec/cmanga/cmanga"
    ln -s "$out/libexec/cmanga/cmanga" "$out/bin/cmanga"
    install -Dm644 ${./debian/gui/cmanga.desktop} "$out/share/applications/cmanga.desktop"
    install -Dm644 ${./debian/gui/cmanga.png} "$out/share/pixmaps/cmanga.png"
    runHook postInstall
  '';

  preFixup = ''
    gappsWrapperArgs+=(--prefix LD_LIBRARY_PATH : "$out/libexec/cmanga/lib:${lib.makeLibraryPath [ vulkan-loader ]}")
  '';
  dontStrip = true;

  meta = {
    description = "Comic reader with on-device image enhancement";
    homepage = "https://github.com/cliecy/CManga";
    license = lib.licenses.gpl3Only;
    platforms = [ "x86_64-linux" ];
    mainProgram = "cmanga";
  };
})
