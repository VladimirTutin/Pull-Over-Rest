@echo off
setlocal
cd /d "%~dp0"
where cargo.exe >nul 2>&1 || (
 if exist "..\local\rust-root.local" for /f "usebackq delims=" %%r in ("..\local\rust-root.local") do (
  if not defined RUSTUP_HOME set "RUSTUP_HOME=%%r\rustup"
  set "PATH=%%r\cargo\bin;%PATH%"
 )
)
where cargo.exe >nul 2>&1 || (
 echo Install Rust and make cargo.exe available on PATH. 1>&2
 exit /b 1
)
set "CARGO_HOME=%CD%\.cargo-cache"
rem Keep the source path in one rustc argument, including spaces and apostrophes.
set "RUSTFLAGS="
set "CARGO_ENCODED_RUSTFLAGS="
set "SOURCE_DIR=%CD:\=\\%"
cargo --config "build.rustflags=['-C','target-feature=+crt-static',\"--remap-path-prefix=%SOURCE_DIR%=voice-runtime\"]" build --release --locked || exit /b 1
