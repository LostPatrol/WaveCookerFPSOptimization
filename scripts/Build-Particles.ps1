# Generates the ten private, preset-specific Niagara variants from the installed game.
param(
    [Parameter(Mandatory)][string]$StockFolder,
    [Parameter(Mandatory)][string]$Destination,
    [Parameter(Mandatory)][string]$UAssetApiDll
)

$ErrorActionPreference = 'Stop'
Add-Type -Path $UAssetApiDll
$engine = [UAssetAPI.UnrealTypes.EngineVersion]::VER_UE4_27

# Names used by both stock terrain impact systems.
$mount = '/Game/WaveCookerFPSOptimization'
$stockMount = '/Game/WeaponsNTools/MicrowaveGun/Particles'
$stock = 'NS_MicrowaveGun_Terrain_Impact_Cheap'
$smoke = 'NE_Smoke_Plume_Constant_01'
$light = 'NE_Light_Flash_Random_01'
$ash = 'P_SK_Burn_Ashes'
$spark = 'NE_Sparks_Exhaust_Burst_01'
$eventSource = 'NE_Sparks_Exhaust_Burst_01001'
$emitterNames = @($smoke, $light, $ash, $spark, $eventSource)

# Returns a tagged property by its serialized name.
function Get-Field($Properties, [string]$Name) {
    $Properties | Where-Object { $_.Name.ToString() -eq $Name }
}

# Registers a serialized UE name for a new scalability tag.
function New-Name($Asset, [string]$Name) {
    [UAssetAPI.UnrealTypes.FName]::new($Asset, $Name, 0)
}

# Adds one all-quality Niagara scalability override to the ash emitter.
function Set-AshScale($Asset, $Emitter) {
    $overrideType = New-Name $Asset 'NiagaraEmitterScalabilityOverride'
    $overridesName = New-Name $Asset 'Overrides'
    $settings = [UAssetAPI.PropertyTypes.Structs.StructPropertyData]::new(
        (New-Name $Asset 'ScalabilityOverrides'), (New-Name $Asset 'NiagaraEmitterScalabilityOverrides'))
    $overrides = [UAssetAPI.PropertyTypes.Objects.ArrayPropertyData]::new($overridesName)
    $overrides.ArrayType = New-Name $Asset 'StructProperty'
    $item = [UAssetAPI.PropertyTypes.Structs.StructPropertyData]::new($overridesName, $overrideType)
    foreach ($flag in 'bOverrideSpawnCountScale', 'bScaleSpawnCount') {
        $enabled = [UAssetAPI.PropertyTypes.Objects.BoolPropertyData]::new((New-Name $Asset $flag))
        $enabled.Value = $true
        $item.Value.Add($enabled)
    }
    $scale = [UAssetAPI.PropertyTypes.Objects.FloatPropertyData]::new((New-Name $Asset 'SpawnCountScale'))
    $scale.Value = 0.5
    $item.Value.Add($scale)
    $overrides.DummyStruct = $item
    $overrides.Value = @($item)
    $settings.Value.Add($overrides)
    $Emitter.Data.Add($settings)
}

# Keeps the stock location-event chain and reduces the visible sparks it spawns.
function Set-SparkDensity($Emitter, [int]$Mode) {
    $handler = (Get-Field $Emitter.Data 'EventHandlerScriptProps').Value
    if ($handler.Count -ne 1) { throw 'Unexpected Wave Cooker spark event layout.' }
    $count = Get-Field $handler[0].Value 'SpawnNumber'
    $cap = Get-Field $handler[0].Value 'MaxEventsPerFrame'
    if (!$count -or !$cap -or $count.Value -le 1) { throw 'The stock spark event is missing its expected spawn settings.' }
    $count.Value = if ($Mode -eq 3) { 2 } else { 1 }
    if ($Mode -eq 4) { $cap.Value = 1 }
}

# Writes an independently named asset with its internal imports and user parameters intact.
function Write-Variant([string]$StockName, [string]$Name, [int]$Mode) {
    $asset = [UAssetAPI.UAsset]::new((Join-Path $StockFolder "$StockName.uasset"), $engine)
    $names = $asset.GetNameMapIndexList()
    for ($index = 0; $index -lt $names.Count; $index++) {
        $nameRef = $names[$index].ToString()
        $replacement = switch ($nameRef) {
            $StockName { $Name }
            "$stockMount/$StockName" { "$mount/$Name" }
        }
        if ($replacement) {
            $asset.SetNameReference($index, [UAssetAPI.UnrealTypes.FString]::new($replacement))
        }
    }
    $system = $asset.Exports | Where-Object { $_.ObjectName.ToString() -eq $Name }
    $handles = (Get-Field $system.Data 'EmitterHandles').Value
    $disabled = switch ($Mode) {
        1 { $smoke }
        2 { $smoke; $light }
        3 { $smoke; $light }
        4 { $smoke; $light; $ash }
        5 { $emitterNames }
    }
    $matched = @{}
    foreach ($handle in $handles) {
        $id = (Get-Field $handle.Value 'Name').Value.ToString()
        $matched[$id] = $true
        if ($id -in $disabled) { (Get-Field $handle.Value 'bIsEnabled').Value = $false }
        if (($id -eq $ash -and $Mode -eq 3) -or ($id -eq $spark -and $Mode -in 3, 4)) {
            $emitter = $asset.Exports[(Get-Field $handle.Value 'Instance').Value.Index - 1]
            if ($id -eq $ash) { Set-AshScale $asset $emitter }
            else { Set-SparkDensity $emitter $Mode }
        }
    }
    if ($matched.Count -ne $emitterNames.Count -or ($emitterNames | Where-Object { !$matched.ContainsKey($_) })) {
        throw "Unexpected emitter layout in $StockName"
    }
    $output = Join-Path $Destination "$Name.uasset"
    $asset.Write($output)
    $readback = [UAssetAPI.UAsset]::new($output, $engine)
    if (!$readback.VerifyBinaryEquality()) { throw "The modified Niagara package did not round trip: $Name" }
}

$null = New-Item -ItemType Directory -Force -Path $Destination
foreach ($mode in 1..5) {
    Write-Variant $stock "NS_CWC_T_Preset$mode" $mode
    Write-Variant "${stock}_Sinusoidal" "NS_CWC_S_Preset$mode" $mode
}
