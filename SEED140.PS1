# Windows trusted host only. Choose a private removable/local transfer path.
param([string]$Path = "SEED140.BIN")
$bytes = New-Object byte[] 4096
$rng = [System.Security.Cryptography.RandomNumberGenerator]::Create()
try { $rng.GetBytes($bytes); [System.IO.File]::WriteAllBytes([System.IO.Path]::GetFullPath($Path), $bytes) }
finally { $rng.Dispose(); [Array]::Clear($bytes, 0, $bytes.Length) }
