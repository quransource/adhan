plugins {
    `java-library`
    kotlin("jvm")
    `maven-publish`
}

base.archivesName.set("adhan-kotlin")

kotlin {
    jvmToolchain(17)
}

dependencies {
    api(project(":java"))
}

publishing {
    publications.register<MavenPublication>("library") {
        artifactId = "adhan-kotlin"
        from(components["java"])
    }
}
