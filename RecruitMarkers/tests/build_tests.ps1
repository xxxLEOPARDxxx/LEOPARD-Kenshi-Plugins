$ErrorActionPreference='Stop'
$module=Split-Path $PSScriptRoot -Parent
$out='D:/DEV/Kenshi/build/RecruitMarkersLeaderTests'
$vc='C:/Program Files (x86)/Microsoft Visual Studio 10.0/VC'
$sdk='C:/Program Files/Microsoft SDKs/Windows/v7.1'
New-Item -ItemType Directory -Force -Path $out | Out-Null
$env:INCLUDE="$vc/include;$sdk/Include;$out"
$env:LIB="$vc/lib/amd64;$sdk/Lib/x64"
$env:PATH="$vc/bin/amd64;$env:PATH"
$source=[IO.File]::ReadAllText("$module/RecruitMarkers.cpp")
function Extract-Source($start, $stop) {
    $begin=$source.IndexOf($start)
    if ($begin -lt 0) { throw "Production boundary not found: $start" }
    $end=$source.IndexOf($stop,$begin)
    if ($end -lt $begin) { throw "Production boundary not found: $stop" }
    $source.Substring($begin,$end-$begin)
}
$underTest=((Extract-Source 'float MarkerRangeSquared(' 'float g_maxDistanceSquared') +
    (Extract-Source 'float g_maxDistanceSquared' 'bool g_debug') +
    (Extract-Source 'unsigned long long Key(' 'struct CacheEntry') +
    (Extract-Source 'struct Marker' 'std::vector<Marker> g_markers') +
    (Extract-Source 'bool HasLiveSquadFollower(' 'std::map<unsigned long long, CacheEntry>::iterator CacheFor(') +
    (Extract-Source 'bool ByVisibility(' 'void RefreshCandidates('))
[IO.File]::WriteAllText("$out/leader_filter_under_test.h",$underTest)
& "$vc/bin/amd64/cl.exe" /nologo /EHsc /MD /O2 /DWIN32 /DNDEBUG "/Fo$out/" "/Fe$out/leader_filter.exe" "$PSScriptRoot/leader_filter.cpp"
if($LASTEXITCODE){exit $LASTEXITCODE}
& "$out/leader_filter.exe"
exit $LASTEXITCODE
