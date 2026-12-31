# QuranSource Adhan for JVM

This directory contains one Gradle build and wrapper. The [Java module](java) owns the calculations, and the [Kotlin/JVM module](kotlin) exposes the Kotlin API. They publish separate Maven artifacts so apps can choose the API they use.

With JDK 17, run the test suites from this directory.

```sh
./gradlew :java:test :kotlin:test
```

On Windows, use `gradlew.bat`. See the [JVM installation guide](../README.md#java-and-kotlinjvm) for the Maven coordinates and local installation commands.
