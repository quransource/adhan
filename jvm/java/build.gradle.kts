plugins {
    `java-library`
    `maven-publish`
}

base.archivesName.set("adhan-java")

publishing {
    publications.register<MavenPublication>("library") {
        artifactId = "adhan-java"
        from(components["java"])
    }
}
