#{
# Meson/meson.build
# Builds the local Source/ game module against the LumenEngine subproject.
#
# Reads  : ModuleDefinition (declared by Source/meson.build), FileSystem, OSName,
#          PythonInterpreter, SourceGlobber, ALL_WARNINGS, GlobalModules,
#          PublicIncludes, RuntimeLibraries, LuminaShaderInstallDir
# Writes : GameTarget
#}

GameDefinition = ModuleDefinition
GameName = GameDefinition.get('Name')
GameRoot = meson.project_source_root() / 'Source'
GamePrivatePath = GameRoot / GameDefinition.get('Private', 'Private')

GameSources = []

if FileSystem.is_dir(GamePrivatePath)
    FindResult = run_command(PythonInterpreter, SourceGlobber, GamePrivatePath, check : false)
    if FindResult.returncode() != 0
        error(
            'Could not list sources for game module @0@: @1@'
            .format(GameName, FindResult.stderr().strip())
        )
    endif
    foreach FilePath : FindResult.stdout().strip().split('\n')
        FilePath = FilePath.strip()
        if FilePath != ''
            GameSources += files(FilePath)
        endif
    endforeach
endif

GameIncludeDirectories = [
    include_directories('../../Source/' / GameDefinition.get('Public', 'Public')),
    include_directories('../../Source/' / GameDefinition.get('Private', 'Private')),
]

GameDependencies = []

foreach DependencyName : GameDefinition.get('Depends', [])
    if not GlobalModules.has_key(DependencyName)
        error(
            'Game module @0@ depends on @1@ which is not built by LumenEngine.'
            .format(GameName, DependencyName)
        )
    endif
    GameDependencies += GlobalModules.get(DependencyName)
    GameIncludeDirectories += PublicIncludes.get(DependencyName, [])
endforeach

GameCppArgs = ALL_WARNINGS
GameCppArgs += '-DLUMINA_SHADER_INSTALL_DIR="' + (get_option('prefix') / LuminaShaderInstallDir) + '"'

GameTarget = executable(
    GameName, GameSources,
    include_directories : GameIncludeDirectories,
    dependencies : GameDependencies,
    cpp_args : GameCppArgs,
    c_args : ALL_WARNINGS,
    install : true,
)

if OSName == 'windows' and RuntimeLibraries.length() > 0
    RuntimeStager = files(
        meson.project_source_root() / 'ThirdParty' / 'LumenEngine' /
        'Scripts' / 'Meson' / 'MesonStageRuntimeDlls.py'
    )
    custom_target(
        GameName + 'RuntimeDlls',
        input : RuntimeLibraries,
        output : GameName + '.runtime.stamp',
        command : [PythonInterpreter, RuntimeStager, '@OUTPUT@', '@INPUT@'],
        build_by_default : true,
        depends : GameTarget,
    )
endif
