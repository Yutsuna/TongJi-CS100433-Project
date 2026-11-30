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

subdir('Source')
subdir('ThirdParty/LumenEngine/Source/Meson')
