#{
# meson.build
# Meson entry-point for the TongJi CS100433 Lumina project.
#
# Mirrors the LumenEngine root build graph: shared game defaults first, then
# the Lumina module declaration, then the engine Source tree, which captures
# the ModuleDefinition left in scope by Source/ as its external game module.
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
)

add_project_arguments('-freflection', language : 'cpp')

subdir('ThirdParty/LumenEngine/Scripts/Meson')
subdir('Source')
subdir('ThirdParty/LumenEngine/Source')
