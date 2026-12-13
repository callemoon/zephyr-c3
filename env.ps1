# Dot-source: . .\env.ps1
$root = $PSScriptRoot
$env:Path = [Environment]::GetEnvironmentVariable('Path','Machine') + ';' + [Environment]::GetEnvironmentVariable('Path','User')
& "$root\.venv\Scripts\Activate.ps1"
$env:ZEPHYR_BASE = "$root\zephyr"
$env:ZEPHYR_TOOLCHAIN_VARIANT = 'zephyr'
$env:ZEPHYR_SDK_INSTALL_DIR = "$root\tools\zephyr-sdk-0.17.0"
$env:PATHEXT += ';.PY'
