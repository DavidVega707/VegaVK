#Requires -Version 5.1
param(
    [string]$ReportsDir = (Join-Path (Split-Path -Parent $PSScriptRoot) 'reports\raw_json')
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$bySel = @{}
foreach ($f in (Get-ChildItem -LiteralPath $ReportsDir -Filter '*.json' | Sort-Object Name)) {
    $j = Get-Content -LiteralPath $f.FullName -Raw -Encoding UTF8 | ConvertFrom-Json
    $sel = if ($j.driver.selection) { [string]$j.driver.selection } else { $f.BaseName }
    $gen = [string]$j.generated_utc
    if ($bySel.ContainsKey($sel) -and $bySel[$sel].GeneratedUtc -ge $gen) { continue }

    $fp = 0; $ff = 0; $fu = 0; $ft = 0
    $bitVerdicts = @{}
    $featFails = [System.Collections.Generic.List[string]]::new()
    foreach ($p in $j.features.PSObject.Properties) {
        foreach ($b in $p.Value.bits.PSObject.Properties) {
            $k = "$($p.Name).$($b.Name)"
            $v = [string]$b.Value.verdict
            $bitVerdicts[$k] = $v
            switch ($v) {
                'pass'        { $fp++ }
                'fail'        { $ff++; $featFails.Add($k) }
                'unsupported' { $fu++ }
                'untested'    { $ft++ }
            }
        }
    }

    $cp = 0; $cf = 0; $cu = 0; $ct = 0
    $coreVerdicts = @{}
    $coreFails = [System.Collections.Generic.List[string]]::new()
    foreach ($c in @($j.core)) {
        $cid = [string]$c.id
        $v   = [string]$c.verdict
        $coreVerdicts[$cid] = $v
        switch ($v) {
            'pass'        { $cp++ }
            'fail'        { $cf++; $coreFails.Add($cid) }
            'unsupported' { $cu++ }
            'untested'    { $ct++ }
        }
    }

    $bySel[$sel] = [PSCustomObject]@{
        Selection    = $sel
        Info         = [string]$j.driver.info
        Api          = [string]$j.driver.api_version
        GeneratedUtc = $gen
        ExtsCount    = @($j.extensions).Count
        TotalPass    = $fp + $cp
        TotalFail    = $ff + $cf
        TotalUnsup   = $fu + $cu
        TotalUntest  = $ft + $ct
        FeatFails    = @($featFails | Sort-Object)
        CoreFails    = @($coreFails | Sort-Object)
        BitVerdicts  = $bitVerdicts
        CoreVerdicts = $coreVerdicts
    }
}

$rows = $bySel.Values | Sort-Object @{E='TotalPass';Descending=$true}, @{E='TotalFail';Descending=$false}, @{E='ExtsCount';Descending=$true}

$md = [System.Collections.Generic.List[string]]::new()
$md.Add('# Comparativa Automatica de Reportes Vulkan (Mali-G720 MC7)')
$md.Add('')
$md.Add('| Driver | API | Exts | **Total PASS** | **Total FAIL** | Unsup | Untested | BC | nullDescriptor | vp_index |')
$md.Add('| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |')
foreach ($r in $rows) {
    $bc = $r.BitVerdicts['VkPhysicalDeviceFeatures.textureCompressionBC']
    $nd = $r.BitVerdicts['VK_EXT_robustness2.nullDescriptor']
    $vp = $r.CoreVerdicts['stress.vp_index_draw_memory']
    $md.Add("| ``$($r.Selection)`` | ``$($r.Api)`` | $($r.ExtsCount) | **$($r.TotalPass)** | **$($r.TotalFail)** | $($r.TotalUnsup) | $($r.TotalUntest) | ``$bc`` | ``$nd`` | ``$vp`` |")
}

$md.Add('')
$md.Add('## Detalle de Fallos por Driver')
foreach ($r in $rows) {
    $allF = @($r.FeatFails) + @($r.CoreFails)
    $md.Add("- **``$($r.Selection)``** (``$($r.Info)``): $($allF.Count) fail(s)")
    if ($allF.Count -gt 0) {
        $md.Add('  - ' + (($allF | ForEach-Object { "``$_``" }) -join ', '))
    }
}

$union = [System.Collections.Generic.HashSet[string]]::new()
foreach ($r in $rows) {
    foreach ($k in $r.BitVerdicts.Keys)  { if ($r.BitVerdicts[$k] -eq 'pass')  { [void]$union.Add("feat:$k") } }
    foreach ($k in $r.CoreVerdicts.Keys) { if ($r.CoreVerdicts[$k] -eq 'pass') { [void]$union.Add("core:$k") } }
}
$md.Add('')
$md.Add("## Techo Comprobado en Hardware (Union de PASS entre todos los builds): **$($union.Count) checks**")

if ($bySel.ContainsKey('panvk_faux123_v1.1.9')) {
    $base = $bySel['panvk_faux123_v1.1.9']
    $md.Add('')
    $md.Add('## Checks que otros drivers PASAN y `panvk_faux123_v1.1.9` NO:')
    foreach ($r in $rows) {
        if ($r.Selection -eq 'panvk_faux123_v1.1.9') { continue }
        $gains = [System.Collections.Generic.List[string]]::new()
        foreach ($k in $r.BitVerdicts.Keys) {
            if ($r.BitVerdicts[$k] -eq 'pass' -and $base.BitVerdicts[$k] -ne 'pass') {
                $gains.Add("$k (faux=$($base.BitVerdicts[$k]))")
            }
        }
        foreach ($k in $r.CoreVerdicts.Keys) {
            if ($r.CoreVerdicts[$k] -eq 'pass' -and $base.CoreVerdicts[$k] -ne 'pass') {
                $gains.Add("$k (faux=$($base.CoreVerdicts[$k]))")
            }
        }
        if ($gains.Count -gt 0) {
            $md.Add("- **``$($r.Selection)``** gana $($gains.Count): " + (($gains | Sort-Object | ForEach-Object { "``$_``" }) -join ', '))
        }
    }
}

$outPath = Join-Path (Split-Path -Parent $ReportsDir) 'comparison_matrix.md'
[System.IO.File]::WriteAllLines($outPath, $md, [System.Text.UTF8Encoding]::new($false))
Get-Content -LiteralPath $outPath
Write-Output "[OK] Saved matrix to: $outPath"
