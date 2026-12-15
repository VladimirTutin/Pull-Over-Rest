param([int]$GameId, [int]$Count=1)
$ErrorActionPreference='Stop'
if(!$GameId){$GameId=(Get-Process -Name vodka | Select-Object -First 1).Id}
$map=[IO.MemoryMappedFiles.MemoryMappedFile]::OpenExisting("Local\CarRestLive_$GameId",[IO.MemoryMappedFiles.MemoryMappedFileRights]::Read)
try {
    $view=$map.CreateViewAccessor(0,4096,[IO.MemoryMappedFiles.MemoryMappedFileAccess]::Read)
    $bytes=[byte[]]::new(1024)
    for($i=0;$i -lt $Count;$i++){
        if($i){Start-Sleep -Milliseconds 500}
        for($retry=0;$retry -lt 10;$retry++){
            $before=$view.ReadInt32(0)
            $stamp=$view.ReadInt64(8)
            $null=$view.ReadArray(16,$bytes,0,$bytes.Length)
            if($before -and !($before -band 1) -and $before -eq $view.ReadInt32(0)){
                $age=[Environment]::TickCount64-$stamp
                $line=[Text.Encoding]::ASCII.GetString($bytes).Split([char]0)[0]
                if($age -gt 2000){"STALE ($age ms) $line"}else{"($age ms) $line"}
                break
            }
            Start-Sleep -Milliseconds 10
        }
        if($retry -eq 10){throw 'Waiting for a complete parking sample'}
    }
} finally {
    if($view){$view.Dispose()}
    $map.Dispose()
}
