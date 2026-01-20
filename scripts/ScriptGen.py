#!/usr/bin/python3

from argparse import ArgumentParser
from sys import argv
from os import listdir, environ, remove
from subprocess import run, PIPE
from os.path import exists, join, realpath, dirname
from platform import system
from re import search

import clang.cindex as clang

import tempfile
import shutil

libclang_search_paths = [
    r'C:\Program Files\LLVM\bin',
    r'C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Tools\LLVM\x64\bin'
]

libclang_root = None

if system() == 'Windows':
    for path in libclang_search_paths:
        if exists(join(path, "libclang.dll")):
            clang.Config.set_library_path(path)
            # Save the LLVM root directory for later in case we need it to set
            # include paths.
            libclang_root = realpath(join(path, ".."))
            break

TEMPLATE_PATTERN = '!![DATA_REGION]!!'

# TODO: This is just taken from a verbose build log and should ideally be
#       automated in some way -- possibly outline the dependency format out of
#       lua into JSON/yaml/etc.?
ADDITIONAL_ARGUMENTS = [
    '-std=gnu++20',
    '-w',

    '-include', 'Hazel/src/hzpch.h',

    '-IHazel/src',
    '-IHazel/vendor',
    '-IHazel/vendor/acl/include',
    '-IHazel/vendor/assimp/include',
    '-IHazel/vendor/backward-cpp',
    '-IHazel/vendor/Box2D/include',
    '-IHazel/vendor/CDT',
    '-IHazel/vendor/choc',
    '-IHazel/vendor/Coral/Coral.Native/Include',
    '-IHazel/vendor/entt/include',
    '-IHazel/vendor/farbot/include',
    '-IHazel/vendor/FastNoise',
    '-IHazel/vendor/filewatch/include',
    '-IHazel/vendor/GLFW/include',
    '-IHazel/vendor/glm',
    '-IHazel/vendor/imgui',
    '-IHazel/vendor/imgui-node-editor',
    '-IHazel/vendor/JoltPhysics/JoltPhysics',
    '-IHazel/vendor/JPLMiniaudioCpp/MiniaudioCpp/MiniaudioCpp/include',
    '-IHazel/vendor/JPLMiniaudioCpp/MiniaudioCpp/MiniaudioCpp/vendor',
    '-IHazel/vendor/JPLSpatial/JPLSpatial/Spatialization/include',
    '-IHazel/vendor/msdf-atlas-gen/msdf-atlas-gen',
    '-IHazel/vendor/msdf-atlas-gen/msdfgen',
    '-IHazel/vendor/magic_enum/include',
    '-IHazel/vendor/miniaudio/include',
    '-IHazel/vendor/NFD-Extended/NFD-Extended/src/include',
    '-IHazel/vendor/NvidiaAftermath/include',
    '-IHazel/vendor/rtm/include',
    '-IHazel/vendor/stb/include',
    '-IHazel/vendor/shaderc/include',
    '-IHazel/vendor/shaderc/libshaderc_util/include',
    '-IHazel/vendor/tracy/tracy/public',
    '-IHazel/vendor/yaml-cpp/include',
    '-INet/Hazel-Net/Source',
    '-INet/Hazel-Net/vendor/GameNetworkingSockets/include',
    f'-I{environ.get('VULKAN_SDK')}/include',

    '-DSPDLOG_USE_STD_FORMAT',
    '-DTRACY_ENABLE',
    '-DTRACY_ON_DEMAND',
    '-DTRACY_CALLSTACK=10',
    '-DGLM_FORCE_DEPTH_ZERO_TO_ONE',
    '-DHZ_PLATFORM_LINUX',
    '-D__EMULATE_UUID',
    '-DBACKWARD_HAS_DW',
    '-DBACKWARD_HAS_LIBUNWIND',
    '-DHZ_DEBUG',
    '-D_DEBUG',
    '-DACL_ON_ASSERT_ABORT',
    '-DHZ_TRACK_MEMORY',
    '-DJPH_DEBUG_RENDERER',
    '-DJPH_FLOATING_POINT_EXCEPTIONS_ENABLED',
    '-DJPH_EXTERNAL_PROFILE',
]


def get_glues(glue_path):
    # Concatenate all files in the glue path into a single temporary file, and return that one for processing.
    with tempfile.NamedTemporaryFile(delete=False, suffix='.cpp', mode='w', encoding='utf-8') as temp:
        for glue_file in [f'{glue_path}/{glue}' for glue in sorted(listdir(glue_path)) if glue.endswith('.cpp')]:
            with open(glue_file, 'r', encoding='utf-8') as f:
                temp.write(f'// --- {glue_file} ---\n')
                shutil.copyfileobj(f, temp)
                temp.write('\n\n')
    return [temp.name]


def cleanup_glues(glues):
    # if there is only one glue, and its a temporary file, delete it
    if len(glues) == 1 and dirname(glues[0]) == tempfile.gettempdir():
        remove(glues[0])


# TODO: It would be more Pythonic to return a generator here rather than
#       taking a callback.
def iter_glue_list(glue, callback, passthrough):
    print(f'Parsing glue source {glue}...')

    index = clang.Index.create().parse(glue, args=ADDITIONAL_ARGUMENTS)

    for diagnostic in index.diagnostics:
        print('\t', diagnostic)

    n = 0

    for child in index.cursor.get_children():
        if child.kind != clang.CursorKind.NAMESPACE:
            continue

        if child.spelling != 'Hazel':
            continue

        for child2 in child.get_children():
            if child2.kind != clang.CursorKind.NAMESPACE:
                continue

            if child2.spelling != 'InternalCalls':
                continue

            for cursor in child2.get_children():
                if cursor.kind != clang.CursorKind.FUNCTION_DECL:
                    continue

                if cursor.spelling == 'RegisterInternalCalls':
                    continue

                n += 1
                callback(cursor, passthrough)

    if n == 0:
        print('warning: No script glue entries in file')
    else:
        print(f'Processed {n} script glue entries')


CS_TYPE_NAME_MAP = {
    'Coral::String': 'NativeString',
    'Coral::Bool32': 'Bool32',
    'Coral::Array': 'NativeArray',
    'Coral::ReflectionType': 'ReflectionType',
    'Coral::ManagedObject': 'NativeInstance<object>',

    'uint64_t': 'ulong',
    'int64_t': 'long',
    'uint32_t': 'uint',
    'int32_t': 'int',
    'uint16_t': 'ushort',
    'int16_t': 'short',
    'uint8_t': 'byte',
    'int8_t': 'char',

    'size_t': 'ulong',
    'Handle': 'ulong',

    'glm::vec4': 'Vector4',
    'glm::vec3': 'Vector3',
    'glm::vec2': 'Vector2',
    'glm::ivec2': 'Vector2i',

    'glm::mat4': 'Matrix4',
    'glm::quat': 'Quaternion',

    'LogLevel': 'Log.LogLevel',
    'Audio::CommandID': 'uint',
    # TODO: Add better cursor-wise handling for this.
    'Noise *': 'IntPtr',
    'Net::Client *': 'IntPtr',
    'Net::Server *': 'IntPtr',
    'Net::Client::ConnectionStatus': 'Net.ClientConnectionStatus',
    'CameraComponent::Type': 'CameraComponentType',
    'ColliderMaterial': 'PhysicsMaterial',
    'RigidBody2DComponent::Type': 'RigidBody2DComponentType',
    'TextureWrap': 'TextureWrapMode',
    'TextureFilter': 'TextureFilterMode',
    'RigidBody2DComponentType': 'RigidBody2DBodyType',
    'ScriptRaycastHit2D': 'RaycastHit2D'
}


def cs_parameter_type_remap(parameter):
    spelling = parameter.spelling

    spelling = spelling.replace('const', '')

    for key, value in CS_TYPE_NAME_MAP.items():
        spelling = spelling.replace(key, value)

    return spelling


def cs_glue_callback(cursor, file):
    function_type = cursor.type

    parameter_types = function_type.argument_types()
    parameter_types_string = ''
    for parameter in parameter_types:
        parameter_types_string += f'{cs_parameter_type_remap(parameter)}, '

    return_type = function_type.get_result()
    return_type_string = cs_parameter_type_remap(return_type)

    file.write('\t\tinternal static delegate* unmanaged')
    file.write(f'<{parameter_types_string}{return_type_string}> ')
    file.write(f'{cursor.spelling};\n')


def generate_cs(file, glue_path):
    glues = get_glues(glue_path)

    for glue in glues:
        iter_glue_list(glue, cs_glue_callback, file)

    cleanup_glues(glues)


def cxx_glue_callback(cursor, file):
    file.write(f'\t\tusing {cursor.spelling}_t = {cursor.type.spelling};\n')
    file.write(f'\t\textern {cursor.spelling}_t {cursor.spelling};\n')
    file.write(f'\t\tHZ_ADD_INTERNAL_CALL({cursor.spelling});\n')


def handle_cxx_include(file, glue):
    n = 0

    with open(glue) as glue_file:
        for line in glue_file:
            if len(line) < len('#include'):
                continue

            line = line.lstrip()
            if line[0] != '#':
                continue

            line = line[1:].lstrip()
            if line.find('include') != 0:
                continue

            n += 1
            file.write(f'#{line}')

    return n


def generate_cxx(file, glue_path):
    glues = get_glues(glue_path)

    print('Processing script glue includes...')
    n = 0
    for glue in glues:
        n += handle_cxx_include(file, glue)

    print(f'Processed {n} includes')

    file.write('''
namespace Hazel::InternalCalls {
\tusing namespace InternalCallsHelpers;

\tvoid RegisterInternalCalls(Coral::ManagedAssembly& coreAssembly) {
''')
    for glue in glues:
        iter_glue_list(glue, cxx_glue_callback, file)

    file.write('''
\t}
}
''')

    cleanup_glues(glues)


generators = {
    'cs': generate_cs,
    'cxx': generate_cxx
}

parser = ArgumentParser(
    description='Generates managed/native interfaces for Hazel')

parser.add_argument(
    '-t', '--type',
    required=True,
    type=str,
    choices=generators.keys(),
    help='The generator language to emit')

parser.add_argument(
    '-C', '--glue-path',
    required=True,
    type=str,
    help='The directory containing script glue definitions to parse')

parser.add_argument(
    '-o', '--output',
    required=True,
    type=str,
    help='The interface file to emit')

parser.add_argument(
    '-l', '--template',
    type=str,
    default=None,
    help='The interface template file to use')

parser.add_argument(
    '-s', '--cominc',
    type=str,
    default=None,
    help='Compiler-lib include path. Libclang defaults may not be sufficient')

args = parser.parse_args(argv[1:])

if args.cominc:
    for inc_path in args.cominc.split(';'):
        if inc := inc_path.strip():
            ADDITIONAL_ARGUMENTS.append(f'-I{inc}')
else:
    print('`-s` not specified, attempting to autodetect from `clang -v`...')

    try:
        clang_v = run(['clang', '-v'], stderr=PIPE)
        clang_output = clang_v.stderr.decode()
    except FileNotFoundError:
        print("clang not found in PATH.")
        clang_output = ""

    clang_version = None
    installed_dir = None

    for clang_line in clang_output.split('\n'):
        if not clang_version:
            version = search(r'clang version ([0-9]+)', clang_line)
            if version is not None:
                clang_version = version.groups()[0]
        if not installed_dir:
            inst = search(r'InstalledDir:\s+(.+)', clang_line)
            if inst is not None:
                installed_dir = inst.groups()[0]

    if clang_version and installed_dir:
        incdir = realpath(f'{installed_dir}/../lib/clang/{clang_version}/include')
        print(f'Deduced clang standard include directory `{incdir}`')
        ADDITIONAL_ARGUMENTS.append(f'-I{incdir}')
    elif libclang_root is not None:
        # Fallback: use the libclang_root and the detected version (if any)
        if clang_version is None:
            # Try to guess the version from the include directory
            # e.g., look for the first directory in libclang_root/lib/clang/
            clang_include_dir = join(libclang_root, "lib", "clang")
            if exists(clang_include_dir):
                try:
                    # Pick the first version directory found
                    versions = [d for d in listdir(clang_include_dir) if not d.startswith('.')]
                    if versions:
                        clang_version = sorted(versions)[-1]  # Use the highest version
                except Exception:
                    pass
        if clang_version:
            incdir = realpath(join(libclang_root, "lib", "clang", clang_version, "include"))
            print(f'Fallback: using clang standard include directory `{incdir}`')
            ADDITIONAL_ARGUMENTS.append(f'-I{incdir}')
    else:
        print('Failed to deduce clang standard include directory')

if args.template is None:
    template_source = TEMPLATE_PATTERN
else:
    with open(args.template) as f:
        template_source = f.read()

with open(args.output, 'w') as out_file:
    pattern_idx = template_source.index(TEMPLATE_PATTERN)

    out_file.write(f"""/// !!! WARNING !!!
/// This file was generated by ScriptGen.py and should not be directly modified
/// as changes will NOT be preserved by future generation. Please make any
/// updates either to the templates in Hazel-ScriptGen or the generator script
/// itself.

/// For more information on using ScriptGen, see
/// https://docs.hazelengine.com/HazelForEngineers/Scripting/Extending/ScriptGlue

/// Generated using '{' '.join(argv)}'

""")

    out_file.write(template_source[:pattern_idx])

    source = generators[args.type](out_file, args.glue_path)

    out_file.write(template_source[pattern_idx + len(TEMPLATE_PATTERN):])
