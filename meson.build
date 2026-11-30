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

FileSystem       = LumenEngine.get_variable('FileSystem')
OSName           = LumenEngine.get_variable('OSName')
PythonInterpreter = LumenEngine.get_variable('PythonInterpreter')
SourceGlobber    = LumenEngine.get_variable('SourceGlobber')
RuntimeStager    = LumenEngine.get_variable('RuntimeStager')
ALL_WARNINGS     = LumenEngine.get_variable('ALL_WARNINGS')
GlobalModules    = LumenEngine.get_variable('GlobalModules')
PublicIncludes   = LumenEngine.get_variable('PublicIncludes')
RuntimeLibraries = LumenEngine.get_variable('RuntimeLibraries')

subdir('Source')
subdir('Scripts/Meson')
