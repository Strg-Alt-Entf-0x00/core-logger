[CmdletBinding()]
param(
    [ValidateSet('Release', 'Debug')]
    [string]$Configuration = 'Release',
    [ValidateSet('x86', 'x64', 'arm64')]
    [string]$Architecture,
    [switch]$JsonSupport,
    [string]$Generator
)

$ErrorActionPreference = 'Stop'
$projectRoot = $PSScriptRoot

function Get-HostArchitecture {
    $architecture = $env:PROCESSOR_ARCHITEW6432
    if (-not $architecture) {
        $architecture = $env:PROCESSOR_ARCHITECTURE
    }
    if (-not $architecture) {
        $architecture = [System.Runtime.InteropServices.RuntimeInformation]::OSArchitecture.ToString()
    }

    switch -Regex ($architecture.ToLowerInvariant()) {
        '^(arm64|aarch64)$' { return 'arm64' }
        '^(amd64|x64|x86_64)$' { return 'x64' }
        '^(x86|i[3-6]86)$' { return 'x86' }
        default { throw "Unsupported host architecture: $architecture" }
    }
}

if (-not $Architecture) {
    $Architecture = Get-HostArchitecture
}

$Architecture = $Architecture.ToLowerInvariant()
$hostArchitecture = Get-HostArchitecture
$isWindowsHost = $env:OS -eq 'Windows_NT'
if (-not $Generator -and $isWindowsHost) {
    $Generator = 'Visual Studio 17 2022'
}

if ($Generator) {
    $generatorArguments = @('-G', $Generator)
} else {
    $generatorArguments = @()
}

if ($isWindowsHost -and $Generator -like 'Visual Studio*') {
    $visualStudioArchitecture = switch ($Architecture) {
        'x86' { 'Win32' }
        'x64' { 'x64' }
        'arm64' { 'ARM64' }
    }
    $generatorArguments += @('-A', $visualStudioArchitecture)
} elseif ($Architecture -ne $hostArchitecture) {
    throw "Generator '$Generator' cannot target $Architecture from a $hostArchitecture host."
}

$buildFolder = "$Configuration-$Architecture"
$buildDirectory = Join-Path $projectRoot (Join-Path '.builds' $buildFolder)
$installDirectory = Join-Path (Join-Path $projectRoot '.dist') $buildFolder

$logDirectory = Join-Path $projectRoot '.logs'
$timestamp = Get-Date -Format 'yyyy-MM-dd_HH-mm-ss'
$logPath = Join-Path $logDirectory "${timestamp}_${Configuration}_${Architecture}_build.log"
$collisionNumber = 1
while (Test-Path -LiteralPath $logPath) {
    $logPath = Join-Path $logDirectory (
        '{0}_build_{1:D2}.log' -f $timestamp, $collisionNumber
    )
    $collisionNumber++
}
$utf8NoBom = New-Object System.Text.UTF8Encoding($false)

New-Item -ItemType Directory -Force -Path @(
    $buildDirectory,
    $installDirectory,
    $logDirectory
) | Out-Null
[System.IO.File]::WriteAllText($logPath, '', $utf8NoBom)

function Write-BuildLog {
    param(
        [string]$Message,
        [string]$Level = 'INFO ',
        [string]$Stage = $script:BuildStage
    )

    $now = [DateTimeOffset]::Now
    $line = '[' + $now.ToString('yyyy-MM-dd') + '] [' +
        $now.ToString('HH:mm:ss.fffzzz') + "] [$Level] [$Stage] $Message"
    Write-Host $Message
    [System.IO.File]::AppendAllText($logPath, $line + [Environment]::NewLine, $utf8NoBom)
}

function Repair-StaleCMakeCache {
    param([string[]]$Arguments, [string]$Stage)

    $buildPath = $null
    $sourcePath = $PSScriptRoot
    $requestedGenerator = $null
    $requestedPlatform = $null
    for ($index = 0; $index -lt ($Arguments.Count - 1); $index++) {
        if ($Arguments[$index] -ieq '-B') { $buildPath = $Arguments[$index + 1] }
        elseif ($Arguments[$index] -ieq '-S') { $sourcePath = $Arguments[$index + 1] }
        elseif ($Arguments[$index] -ieq '-G') { $requestedGenerator = $Arguments[$index + 1] }
        elseif ($Arguments[$index] -ieq '-A') { $requestedPlatform = $Arguments[$index + 1] }
    }
    if (-not $buildPath) { return }

    $buildPath = [System.IO.Path]::GetFullPath($buildPath).TrimEnd([char[]]@('\', '/'))
    $sourcePath = [System.IO.Path]::GetFullPath($sourcePath).TrimEnd([char[]]@('\', '/'))
    $projectPath = [System.IO.Path]::GetFullPath($PSScriptRoot).TrimEnd([char[]]@('\', '/'))
    $projectPrefix = $projectPath + [System.IO.Path]::DirectorySeparatorChar
    if (-not $buildPath.StartsWith($projectPrefix, [StringComparison]::OrdinalIgnoreCase)) {
        throw "Refusing to repair CMake cache outside the project: $buildPath"
    }
    $cachePath = Join-Path $buildPath 'CMakeCache.txt'
    if (-not (Test-Path -LiteralPath $cachePath -PathType Leaf)) { return }

    $cache = Get-Content -LiteralPath $cachePath -ErrorAction Stop
    $sourceEntry = $cache | Where-Object { $_ -match '^CMAKE_HOME_DIRECTORY:INTERNAL=' } | Select-Object -First 1
    $buildEntry = $cache | Where-Object { $_ -match '^CMAKE_CACHEFILE_DIR:INTERNAL=' } | Select-Object -First 1
    $generatorEntry = $cache | Where-Object { $_ -match '^CMAKE_GENERATOR:INTERNAL=' } | Select-Object -First 1
    $platformEntry = $cache | Where-Object { $_ -match '^CMAKE_GENERATOR_PLATFORM:INTERNAL=' } | Select-Object -First 1
    $cachedSource = if ($sourceEntry) { $sourceEntry -replace '^CMAKE_HOME_DIRECTORY:INTERNAL=', '' } else { '' }
    $cachedBuild = if ($buildEntry) { $buildEntry -replace '^CMAKE_CACHEFILE_DIR:INTERNAL=', '' } else { '' }
    $cachedGenerator = if ($generatorEntry) { $generatorEntry -replace '^CMAKE_GENERATOR:INTERNAL=', '' } else { '' }
    $cachedPlatform = if ($platformEntry) { $platformEntry -replace '^CMAKE_GENERATOR_PLATFORM:INTERNAL=', '' } else { '' }
    $cachedSourcePath = if ($cachedSource) {
        [System.IO.Path]::GetFullPath($cachedSource).TrimEnd([char[]]@('\', '/'))
    } else { '' }
    $cachedBuildPath = if ($cachedBuild) {
        [System.IO.Path]::GetFullPath($cachedBuild).TrimEnd([char[]]@('\', '/'))
    } else { '' }
    $sourceMismatch = $cachedSourcePath -and -not [string]::Equals(
        $cachedSourcePath, $sourcePath, [StringComparison]::OrdinalIgnoreCase)
    $buildMismatch = $cachedBuildPath -and -not [string]::Equals(
        $cachedBuildPath, $buildPath, [StringComparison]::OrdinalIgnoreCase)
    $generatorMismatch = $requestedGenerator -and -not [string]::Equals(
        $cachedGenerator, $requestedGenerator, [StringComparison]::OrdinalIgnoreCase)
    $platformMismatch = $requestedPlatform -and -not [string]::Equals(
        $cachedPlatform, $requestedPlatform, [StringComparison]::OrdinalIgnoreCase)
    if ($sourceMismatch -or $buildMismatch -or $generatorMismatch -or $platformMismatch) {
        Write-BuildLog -Message "Stale CMake cache detected; recreating generated build directory '$buildPath'." -Level 'WARN ' -Stage $Stage
        Remove-Item -LiteralPath $buildPath -Recurse -Force -ErrorAction Stop
    }
}

function Invoke-LoggedCommand {
    param(
        [string]$FilePath,
        [string[]]$Arguments,
        [string]$Stage
    )

    if (-not $Stage) {
        $Stage = if ($FilePath -match 'ctest') { 'test' }
            elseif ($FilePath -match 'cpack') { 'package' }
            elseif ($Arguments -contains '--install') { 'install' }
            elseif ($Arguments -contains '--build') { 'compile' }
            else { 'cmake' }
    }
    $script:BuildStage = $Stage
    if ([System.IO.Path]::GetFileNameWithoutExtension($FilePath) -ieq 'cmake' -and $Arguments -contains '-B') {
        Repair-StaleCMakeCache -Arguments $Arguments -Stage $Stage
    }
    Write-BuildLog -Message ('> {0} {1}' -f $FilePath, ($Arguments -join ' ')) -Stage $Stage
    $previousPreference = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try {
        & $FilePath @Arguments 2>&1 | ForEach-Object {
            if ($_ -is [System.Management.Automation.ErrorRecord]) {
                $line = $_.Exception.Message
            } else {
                $line = [string]$_
            }
            $level = 'INFO '
            if ($line -match '(?i)(CMake Error|fatal error|errors while running CTest|error [A-Z]+\d+)') {
                $level = 'ERROR'
            }
            elseif ($line -match '(?i)(CMake Warning|warning [A-Z]+\d+)') {
                $level = 'WARN '
            }
            Write-BuildLog -Message $line -Level $level -Stage $Stage
        }
        $commandExitCode = $LASTEXITCODE
    }
    finally {
        $ErrorActionPreference = $previousPreference
    }

    if ($commandExitCode -ne 0) {
        throw "$FilePath exited with code $commandExitCode."
    }
    Write-BuildLog -Message "Command completed successfully [exit=0]" -Level 'SUCCESS' -Stage $Stage
}

try {
    $script:BuildStage = 'build'
    Write-BuildLog -Message "core-logger build started; configuration=$Configuration; log=$logPath" -Level 'START' -Stage 'build'
    $jsonSupportValue = if ($JsonSupport) { 'ON' } else { 'OFF' }
    $configureArguments = $generatorArguments + @(
        '-S', $projectRoot,
        '-B', $buildDirectory,
        "-DCMAKE_INSTALL_PREFIX=$installDirectory",
        "-DCORE_LOGGER_ARCHITECTURE=$Architecture",
        '-DCORE_LOGGER_BUILD_EXAMPLES=ON',
        '-DCORE_LOGGER_BUILD_TESTS=ON',
        "-DCORE_LOGGER_JSON_SUPPORT=$jsonSupportValue"
    )
    if ($Generator -notlike 'Visual Studio*' -and $Generator -notlike '*Multi-Config*') {
        $configureArguments += "-DCMAKE_BUILD_TYPE=$Configuration"
    }

    Invoke-LoggedCommand -FilePath 'cmake' -Arguments $configureArguments
    Invoke-LoggedCommand -FilePath 'cmake' -Arguments @(
        '--build', $buildDirectory,
        '--config', $Configuration,
        '--parallel'
    )
    $canRunTests = $true
    if ($isWindowsHost) {
        if ($hostArchitecture -eq 'x64') {
            $canRunTests = $Architecture -in @('x86', 'x64')
        } elseif ($hostArchitecture -eq 'x86') {
            $canRunTests = $Architecture -eq 'x86'
        }
    } else {
        $canRunTests = $Architecture -eq $hostArchitecture
    }

    if ($canRunTests) {
        Invoke-LoggedCommand -FilePath 'ctest' -Arguments @(
            '--test-dir', $buildDirectory,
            '-C', $Configuration,
            '--output-on-failure'
        ) -Stage 'test'
    } else {
        Write-BuildLog -Message "Skipping test execution: $Architecture binaries cannot run on the $hostArchitecture host." -Level 'WARN ' -Stage 'test'
    }

    Invoke-LoggedCommand -FilePath 'cmake' -Arguments @(
        '--install', $buildDirectory,
        '--config', $Configuration,
        '--prefix', $installDirectory
    ) -Stage 'install'

    $packageConsumerSource = Join-Path (Join-Path $projectRoot 'tests') 'package-consumer'
    $packageConsumerBuild = Join-Path $buildDirectory 'package-consumer'
    $packageConsumerConfigureArguments = $generatorArguments + @(
        '-S', $packageConsumerSource,
        '-B', $packageConsumerBuild,
        "-DCMAKE_PREFIX_PATH=$installDirectory"
    )
    if ($Generator -notlike 'Visual Studio*' -and $Generator -notlike '*Multi-Config*') {
        $packageConsumerConfigureArguments += "-DCMAKE_BUILD_TYPE=$Configuration"
    }
    Invoke-LoggedCommand -FilePath 'cmake' -Arguments $packageConsumerConfigureArguments -Stage 'package-test'
    Invoke-LoggedCommand -FilePath 'cmake' -Arguments @(
        '--build', $packageConsumerBuild,
        '--config', $Configuration,
        '--parallel'
    ) -Stage 'package-test'
    if ($canRunTests) {
        Invoke-LoggedCommand -FilePath 'ctest' -Arguments @(
            '--test-dir', $packageConsumerBuild,
            '-C', $Configuration,
            '--output-on-failure'
        ) -Stage 'package-test'
    }

    Invoke-LoggedCommand -FilePath 'cpack' -Arguments @(
        '--config', (Join-Path $buildDirectory 'CPackConfig.cmake'),
        '-C', $Configuration,
        '--verbose'
    ) -Stage 'package'
    $packageStageDirectory = Join-Path $installDirectory '_CPack_Packages'
    if (Test-Path -LiteralPath $packageStageDirectory -PathType Container) {
        Remove-Item -LiteralPath $packageStageDirectory -Recurse -Force -ErrorAction Stop
    }

    Write-BuildLog -Message 'Build, tests, example compilation, installation, and packaging completed successfully.' -Level 'SUCCESS' -Stage 'build'
    exit 0
}
catch {
    Write-BuildLog -Message $_.Exception.Message -Level 'ERROR' -Stage $script:BuildStage
    Write-BuildLog -Message 'Build finished with failure [exit=1]' -Level 'FAILED' -Stage 'build'
    exit 1
}
