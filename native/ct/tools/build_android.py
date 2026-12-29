#!/usr/bin/env python3
"""build_android.py [--abi arm64-v8a|x86_64] [--sdk DIR] [--java DIR] [--key FILE] [--out FILE]: the game as an Android
package, with what native/ct/assets holds: game.dat, and the movies when they are there. For one's own phone: the package
has the cartridge's data in it, so it is not to be given away. A download (release/README.md) has none, and asks for the
player's files itself. This needs the Android SDK (platforms;android-35, build-tools;35.0.0, an NDK), Java, and on PATH cmake,
ninja, glslangValidator and spirv-cross.

The key is made the first time and has to be kept: Android puts a newer package over an older one only when both are
signed with the same key, and with another one the game's saves go when the old one is removed."""
import argparse, glob, os, shutil, subprocess, sys, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
GAME = os.path.dirname(HERE)
ROOT = os.path.dirname(os.path.dirname(GAME))
sys.path.insert(0, HERE)
from convert import pack

PACKAGE = 'com.ctfork.chronotrigger'
PASSWORD = 'android'                    # of a key file that never leaves this computer


def run(*command, **more):
    done = subprocess.run([str(part) for part in command], stdin=subprocess.DEVNULL, **more)
    if done.returncode:
        sys.exit(f'build_android.py: {os.path.basename(str(command[0]))} failed')


def main():
    windows = os.name == 'nt'
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--abi', default='arm64-v8a', choices=('arm64-v8a', 'x86_64'))
    parser.add_argument('--sdk', default=os.environ.get('ANDROID_HOME'))
    parser.add_argument('--java', default=os.environ.get('JAVA_HOME'))
    parser.add_argument('--engine', default=os.path.join(os.path.dirname(ROOT), 'nativeshvc'))
    parser.add_argument('--key', default=os.path.join(GAME, 'build', 'android.keystore'))
    parser.add_argument('--out')
    options = parser.parse_args()
    if not options.sdk or not options.java:
        parser.error('--sdk and --java, or ANDROID_HOME and JAVA_HOME, say where the Android SDK and Java are')

    tools = os.path.join(options.sdk, 'build-tools', '35.0.0')
    platform = os.path.join(options.sdk, 'platforms', 'android-35', 'android.jar')
    ndks = sorted(glob.glob(os.path.join(options.sdk, 'ndk', '*')))
    if not ndks:
        sys.exit('build_android.py: the SDK has no NDK')
    ndk = ndks[-1]
    strip = glob.glob(os.path.join(ndk, 'toolchains', 'llvm', 'prebuilt', '*', 'bin', 'llvm-strip*'))[0]
    env = dict(os.environ, JAVA_HOME=options.java)
    exe, script = ('.exe', '.bat') if windows else ('', '')

    build = os.path.join(GAME, 'build', 'android-' + options.abi)
    english = not any(language == pack.JAPANESE and name == 'dialogue_texts_00' for language, name, *_ in
                      pack.read(os.path.join(GAME, 'assets', 'game.dat')))
    run('cmake', '-S', GAME, '-B', build, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release', '-DNSHVC_ROOT=' + options.engine.replace('\\', '/'),
        '-DNSHVC_HOST=android', '-DNSHVC_RENDER=vulkan', '-DNSHVC_PYTHON=' + sys.executable.replace('\\', '/'),
        '-DCT_ENGLISH_ONLY=' + ('ON' if english else 'OFF'), '-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON',
        '-DCMAKE_TOOLCHAIN_FILE=' + os.path.join(ndk, 'build', 'cmake', 'android.toolchain.cmake').replace('\\', '/'),
        '-DANDROID_ABI=' + options.abi, '-DANDROID_PLATFORM=android-26')
    run('cmake', '--build', build)

    # what goes into the package: the data, and of the shaders those that Vulkan reads
    made = os.path.join(build, 'apk')
    package = os.path.join(build, 'package')
    shutil.rmtree(package, ignore_errors=True)
    os.makedirs(os.path.join(package, 'assets', 'shaders'))
    for path in glob.glob(os.path.join(GAME, 'assets', '*.dat')) + glob.glob(os.path.join(GAME, 'assets', '*.str')):
        os.link(path, os.path.join(package, 'assets', os.path.basename(path)))
    for path in glob.glob(os.path.join(made, 'assets', 'shaders', '*.spv')):
        shutil.copy(path, os.path.join(package, 'assets', 'shaders'))
    count = subprocess.run(['git', '-C', ROOT, 'rev-list', '--count', 'HEAD'], capture_output=True, text=True).stdout.strip()
    with open(os.path.join(ROOT, 'release', 'VERSION')) as file:
        version = file.read().strip()
    with open(os.path.join(HERE, 'android', 'AndroidManifest.xml'), encoding='utf-8') as file:
        manifest = file.read().replace('@PACKAGE@', PACKAGE).replace('@TITLE@', 'Chrono Trigger')
    with open(os.path.join(package, 'AndroidManifest.xml'), 'w', encoding='utf-8') as file:
        file.write(manifest)

    bare, whole = os.path.join(build, 'bare.apk'), os.path.join(build, 'aligned.apk')
    out = options.out or os.path.join(build, 'Chrono Trigger.apk')
    run(os.path.join(tools, 'aapt2' + exe), 'compile', '--dir', os.path.join(made, 'res'), '-o', os.path.join(build, 'res.zip'))
    run(os.path.join(tools, 'aapt2' + exe), 'link', '-o', bare, '-I', platform, '--manifest',
        os.path.join(package, 'AndroidManifest.xml'), '-A', os.path.join(package, 'assets'), '-0', 'str', '-0', 'dat',
        '--min-sdk-version', '26', '--target-sdk-version', '35', '--version-code', count or '1',
        '--version-name', f'{version}.{count or 1}', os.path.join(build, 'res.zip'))
    library = os.path.join(package, 'libct.so')
    run(strip, '-o', library, os.path.join(made, 'lib', options.abi, 'libct.so'))
    with zipfile.ZipFile(bare, 'a', zipfile.ZIP_DEFLATED) as archive:
        archive.write(library, f'lib/{options.abi}/libct.so')
    if not os.path.exists(options.key):
        os.makedirs(os.path.dirname(os.path.abspath(options.key)), exist_ok=True)
        run(os.path.join(options.java, 'bin', 'keytool' + exe), '-genkeypair', '-keystore', options.key, '-storepass', PASSWORD,
            '-keypass', PASSWORD, '-alias', 'game', '-keyalg', 'RSA', '-keysize', '2048', '-validity', '10000', '-dname', 'CN=game')
        print('made the signing key', options.key, '- keep it')
    run(os.path.join(tools, 'zipalign' + exe), '-f', '-P', '16', '4', bare, whole)
    run(os.path.join(tools, 'apksigner' + script), 'sign', '--ks', options.key, '--ks-pass', 'pass:' + PASSWORD,
        '--ks-key-alias', 'game', '--out', out, whole, env=env)
    run(os.path.join(tools, 'apksigner' + script), 'verify', out, env=env)
    os.remove(bare)
    os.remove(whole)
    print(f'{out}: {os.path.getsize(out) / 1e6:.0f} MB, {options.abi}, version {version}.{count or 1}')


main()
