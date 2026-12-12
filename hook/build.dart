import 'dart:io';

import 'package:code_assets/code_assets.dart';
import 'package:hooks/hooks.dart';
import 'package:logging/logging.dart';
import 'package:native_toolchain_cmake/native_toolchain_cmake.dart';

void main(List<String> args) async {
  await build(args, (input, output) async {
    if (!input.config.buildCodeAssets) return;

    final sourceDir = input.packageRoot.resolve('driver/');
    final installDir = input.outputDirectory.resolve('install/');

    final builder = CMakeBuilder.create(
      name: 'dart_odbc',
      sourceDir: sourceDir,
      defines: {
        'CMAKE_BUILD_TYPE': 'Release',
        'CMAKE_INSTALL_PREFIX': installDir.toFilePath(),
      },
      targets: ['install'],
    );
    await builder.run(
      input: input,
      output: output,
      logger: Logger('dart_odbc'),
    );

    final fileName =
        input.config.code.targetOS.dylibFileName('dart_odbc_driver');
    output.assets.code.add(
      CodeAsset(
        package: input.packageName,
        name: 'src/libodbc.dart',
        linkMode: DynamicLoadingBundled(),
        file: installDir.resolve('lib/$fileName'),
      ),
    );

    // Rebuild when native sources change
    output.dependencies.add(sourceDir.resolve('CMakeLists.txt'));
    await addDir(output, sourceDir.resolve('src/'));
    await addDir(output, sourceDir.resolve('include/'));
  });
}

Future<void> addDir(BuildOutputBuilder output, Uri dir) async {
  await for (final entity in Directory.fromUri(dir).list(recursive: true)) {
    if (entity is File) output.dependencies.add(entity.uri);
  }
}
