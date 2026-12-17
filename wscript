#! /usr/bin/env python
# encoding: utf-8
# Copyright 2026 ZaFREE
# waf drives the CMake of the PhysX SDK

import glob
import os
import shutil
import subprocess

top = '.'
out = 'build'
APPNAME = 'PhysX'
VERSION = '5.1'

ANDROID_ABI = ['arm64-v8a', 'armeabi-v7a', 'x86_64']

def options(opt):
	grp = opt.add_option_group('PhysX')
	grp.add_option('--android', default = '', help = 'ABI: ' + ' '.join(ANDROID_ABI))
	grp.add_option('--ndk', default = '', help = 'NDK folder, found by itself when empty')
	grp.add_option('--api', default = '24', help = 'lowest Android API [default: %default]')
	grp.add_option('--arch', default = 'x64', help = 'Windows x64 or x86 [default: %default]')

def sdk_dir():
	return os.environ.get('ANDROID_HOME') or os.path.expanduser('~/AppData/Local/Android/Sdk' if os.name == 'nt' else '~/Android/Sdk')

def version_of(path):
	name = os.path.basename(path)
	return [int(x) for x in name.split('.') if x.isdigit()]

def find_tool(conf, name):
	# the cmake of the Android SDK first, it brings ninja too
	exe = name + ('.exe' if os.name == 'nt' else '')
	found = sorted(glob.glob(os.path.join(sdk_dir(), 'cmake', '*')), key = version_of)
	for folder in reversed(found):
		path = os.path.join(folder, 'bin', exe)
		if os.path.isfile(path) and version_of(folder) >= [3, 21]:
			return path
	path = shutil.which(name)
	if not path:
		conf.fatal(name + ' not found')
	return path

def msvc_env(conf, arch):
	# environment after vcvarsall
	vswhere = os.path.join(os.environ.get('ProgramFiles(x86)', ''), 'Microsoft Visual Studio', 'Installer', 'vswhere.exe')
	if not os.path.isfile(vswhere):
		conf.fatal('Visual Studio not found')
	root = subprocess.check_output([vswhere, '-latest', '-products', '*', '-property', 'installationPath'], text = True).strip()
	bat = os.path.join(root, 'VC', 'Auxiliary', 'Build', 'vcvarsall.bat')
	text = subprocess.check_output('call "%s" %s >nul && set' % (bat, arch), shell = True, text = True, errors = 'replace')
	return dict(line.split('=', 1) for line in text.splitlines() if '=' in line[1:])

def configure(conf):
	root = conf.path.abspath().replace('\\', '/')
	cmake = find_tool(conf, 'cmake')
	args = ['-G', 'Ninja',
		'-DCMAKE_MAKE_PROGRAM=' + find_tool(conf, 'ninja').replace('\\', '/'),
		'-DCMAKE_BUILD_TYPE=Release',
		'-DPX_GENERATE_STATIC_LIBRARIES=ON',
		'-DPX_GENERATE_GPU_PROJECTS=OFF',
		'-DPX_BUILDSNIPPETS=OFF',
		'-DPX_BUILDPVDRUNTIME=OFF']
	env = {}
	abi = conf.options.android

	if abi:
		if abi not in ANDROID_ABI:
			conf.fatal('unknown ABI ' + abi)
		ndk = conf.options.ndk or os.environ.get('ANDROID_NDK_HOME', '')
		if not ndk:
			found = sorted(glob.glob(os.path.join(sdk_dir(), 'ndk', '*')), key = version_of)
			ndk = found[-1] if found else ''
		if not os.path.isdir(ndk):
			conf.fatal('NDK not found, use --ndk=PATH')
		name = 'android_' + abi
		args += ['-DCMAKE_TOOLCHAIN_FILE=' + ndk.replace('\\', '/') + '/build/cmake/android.toolchain.cmake',
			'-DANDROID_ABI=' + abi,
			'-DANDROID_PLATFORM=android-' + conf.options.api,
			'-DANDROID_STL=c++_static']
	else:
		arch = conf.options.arch
		if os.name != 'nt' or arch not in ('x64', 'x86'):
			conf.fatal('Windows build needs Windows and --arch=x64 or x86')
		name = 'win_' + arch
		env = msvc_env(conf, arch)
		args.append('-DNV_USE_STATIC_WINCRT=ON')
		if arch == 'x86':
			# 32 bit needs the 64 bit bit scan helpers
			args.append('-DCMAKE_CXX_FLAGS=/DWIN32 /D_WINDOWS /EHsc /WX- /FI"%s/platform/windows/px_win32_compat.h"' % root)

	folder = root + '/build/' + name
	args += ['-DPX_OUTPUT_LIB_DIR=' + folder + '/out', '-DPX_OUTPUT_BIN_DIR=' + folder + '/out']

	conf.env.PX_NAME = name
	conf.env.PX_CMAKE = cmake
	conf.env.PX_ARGS = args
	conf.env.PX_ENV = list(env.items())
	conf.msg('Target', name)
	conf.msg('CMake', cmake)

def build(bld):
	root = bld.path.abspath()
	folder = os.path.join(root, 'build', bld.env.PX_NAME)
	env = dict(bld.env.PX_ENV) or None
	jobs = str(bld.jobs)

	for cmd in ([bld.env.PX_CMAKE, '-S', root, '-B', folder] + list(bld.env.PX_ARGS),
			[bld.env.PX_CMAKE, '--build', folder, '--parallel', jobs]):
		if subprocess.call(cmd, env = env):
			bld.fatal('CMake failed for ' + bld.env.PX_NAME)

	libs = glob.glob(os.path.join(folder, 'out', '**', '*.lib'), recursive = True)
	libs += glob.glob(os.path.join(folder, 'out', '**', '*.a'), recursive = True)
	print('%d libraries in %s' % (len(libs), os.path.join(folder, 'out')))
