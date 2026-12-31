plugins {
    `java-library`
    kotlin("jvm")
    `maven-publish`
}

base.archivesName.set("adhan-java")

publishing {
    publications.register<MavenPublication>("library") {
        artifactId = "adhan-java"
        from(components["java"])
    }
}

tasks.named<Jar>("jar") {
    from(rootProject.file("../rust/engine/astronomy/LICENSE")) {
        into("META-INF/licenses")
        rename { "AstronomyEngine-LICENSE" }
    }
}
