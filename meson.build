#{
# meson.build
# Meson entry-point for the TongJi CS100433 Lumina project.
#}

project(
    'Lumina',
    'cpp',
    'c',
    default_options : [
        'cpp_std=c++26',
        'c_std=c23',
        'default_library=shared',
        'warning_level=0',
        'b_ndebug=if-release',
    ],
    meson_version : '>=1.10',
    subproject_dir : 'ThirdParty',
)

add_project_arguments('-freflection', language : 'cpp')

LumenEngine = subproject('LumenEngine')

FileSystem        = LumenEngine.get_variable('FileSystem')
OSName            = LumenEngine.get_variable('OSName')
PythonInterpreter = LumenEngine.get_variable('PythonInterpreter')
SourceGlobber     = LumenEngine.get_variable('SourceGlobber')

ALL_WARNINGS        = LumenEngine.get_variable('ALL_WARNINGS')
GlobalModules       = LumenEngine.get_variable('GlobalModules')
GlobalTestModules   = LumenEngine.get_variable('GlobalTestModules')
GlobalModuleTargets = LumenEngine.get_variable('GlobalModuleTargets')
PublicIncludes      = LumenEngine.get_variable('PublicIncludes')
RuntimeLibraries    = LumenEngine.get_variable('RuntimeLibraries')

SourceRoot = meson.project_source_root() / 'Source'

subdir('Source')

ModuleDefinitions = [ModuleDefinition + { 'SourceDirRel' : '.' }]

subdir('ThirdParty/LumenEngine/Source/Meson/Public')
subdir('ThirdParty/LumenEngine/Source/Meson/Private')
