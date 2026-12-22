$ErrorActionPreference = 'Stop'
$secret = Read-Host 'Enter ElevenLabs API key (hidden input; stored in your Windows user environment)' -AsSecureString
if ($secret.Length -eq 0) {
    throw 'No key was entered.'
}

$pointer = [IntPtr]::Zero
try {
    $pointer = [Runtime.InteropServices.Marshal]::SecureStringToBSTR($secret)
    $value = [Runtime.InteropServices.Marshal]::PtrToStringBSTR($pointer)
    [Environment]::SetEnvironmentVariable('ELEVENLABS_API_KEY', $value, 'User')
    Write-Host 'Saved the key to your Windows user environment without displaying it.'
}
finally {
    if ($pointer -ne [IntPtr]::Zero) {
        [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($pointer)
    }
    $secret.Dispose()
    Remove-Variable value -ErrorAction SilentlyContinue
}
