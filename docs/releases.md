# Create a GitHub release

The [release workflow](../.github/workflows/release.yml) runs when a maintainer pushes a stable `vMAJOR.MINOR.PATCH` tag. It verifies the tag’s commit is on the default branch, checks package versions, and calls the same [test workflow](../.github/workflows/test.yml) used for pull requests. After the suites and package builds pass, it creates a draft GitHub Release with generated notes and checksummed assets. [GitHub CLI release options](https://cli.github.com/manual/gh_release_create)

## Prepare a version

1. Update the changelog and the version declarations in the npm manifest and lockfile, the Rust manifest and lockfile, `python/pyproject.toml`, `jvm/build.gradle.kts`, `c/CMakeLists.txt`, and the .NET project file. Update installation examples that name a version. SwiftPM uses the source tag, and Composer can infer the version for a tagged source checkout or use an explicit path-repository version for an extracted archive.
2. Run the [development checks](development.md) and merge the release changes to the default branch.
3. From the merged commit, verify the version with Python 3.11 or later, create an annotated tag, and push it. Replace `v0.1.0` with the version you are releasing.

   ```sh
   python3 tools/release/check_version.py v0.1.0
   git tag -a v0.1.0 -m "QuranSource Adhan v0.1.0"
   git push origin v0.1.0
   ```

4. Open the draft in **GitHub → Releases**, review the notes and downloads, and publish it. If you need to rerun the workflow before a draft exists, rerun the failed Actions jobs or use `gh workflow run release.yml --ref v0.1.0`. If a previous attempt left a draft for that tag, review its assets before deciding how to proceed. The workflow does not overwrite an existing release.

## Download and verify the packages

| Release asset | Contents |
| --- | --- |
| `quransource-adhan-<version>.tgz` | npm package with JavaScript, declarations, and the astronomy entry point |
| `quransource-adhan-<version>.crate` | Rust crate and its bundled C sources |
| `quransource-adhan-jvm-<version>.zip` | Local Maven repository with Java and Kotlin/JVM artifacts |
| `quransource-adhan-php-<version>.zip` | Composer package source and FFI declarations |
| `quransource-adhan-native-<version>-<runner>-<arch>.zip` | CMake install, Python wheel, and NuGet package for the indicated runner and architecture |
| GitHub source archives | Full tagged source, including the SwiftPM manifest and test fixtures |
| `SHA256SUMS.txt` | Checksums of the attached package assets |

The CMake install contains C and C++ on Linux, macOS, and Windows, with Objective-C on macOS. For PHP, use the Composer archive with the matching shared library from the native bundle. Follow the [package installation guide](../README.md#install-a-package) for source-based builds or treat the extracted Maven or NuGet directory as a local package feed.

On systems with GNU coreutils, run `sha256sum -c SHA256SUMS.txt` from the directory containing all downloaded assets. On macOS, use `shasum -a 256 -c SHA256SUMS.txt`. If you download only one asset, compare its digest to the corresponding line.

## Publish to npm

The first npm release needs an npm account with permission to publish under the `@quransource` scope. Bootstrap the package before enabling [the npm workflow](../.github/workflows/publish-npm.yml):

1. Publish the GitHub Release as described above.
2. Download the release's npm archive and `SHA256SUMS.txt`, and verify the archive's checksum as described above. Sign in with `npm login` and publish the verified archive with `npm publish ./quransource-adhan-<version>.tgz --access public`. Confirm that the npm account has access to the `@quransource` scope. npm may require interactive verification.
3. Configure a [trusted publisher](https://docs.npmjs.com/trusted-publishers/) in the npm package settings: GitHub organization `quransource`, repository `adhan`, workflow filename `publish-npm.yml`, and no environment. Allow `npm publish`. A new trusted publisher expires if it does not successfully publish within two days.
4. Set the GitHub Actions repository variable `NPM_PUBLISH_ENABLED` to `true`, then manually run **Publish npm package** on `main` to verify the trusted publisher.

After setup, every push to `main` runs the npm workflow. It finds the highest stable npm version, increments its patch number in the build workspace, runs the JavaScript suite, tests the packed archive in a fresh consumer, and publishes that archive using GitHub Actions OIDC. Runs are serialized (GitHub queues up to 100) to avoid assigning the same version. A manual run also publishes a new patch version. If a run fails, inspect whether it published before retrying: a manual run assigns a new patch version and publishes the current `main` commit.

These automatic npm versions are independent of the versions stored in the repository and the coordinated GitHub releases for all languages. Publishing a GitHub Release does not itself publish to npm. The source repository must be public for npm provenance.

The workflow creates GitHub release assets using the repository’s Actions token. Publishing to PyPI, crates.io, NuGet.org, Maven Central, or Packagist requires separate registry configuration.
