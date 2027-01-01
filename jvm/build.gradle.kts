import org.gradle.api.publish.PublishingExtension
import org.gradle.api.publish.maven.MavenPublication

plugins {
    kotlin("jvm") version "2.3.21" apply false
}

subprojects {
    group = "com.quransource"
    version = "0.1.11"

    repositories {
        mavenCentral()
    }

    tasks.withType<Test>().configureEach {
        useJUnitPlatform()
    }

    plugins.withId("maven-publish") {
        extensions.configure<PublishingExtension> {
            publications.withType<MavenPublication>().configureEach {
                pom {
                    url.set("https://github.com/quransource/adhan")
                    licenses {
                        license {
                            name.set("MIT")
                            url.set("https://opensource.org/license/mit")
                        }
                    }
                }
            }
        }
    }

    plugins.withId("java") {
        extensions.configure<JavaPluginExtension> {
            toolchain.languageVersion.set(JavaLanguageVersion.of(17))
            withSourcesJar()
            sourceSets.named("test") {
                resources.srcDir(rootProject.file("../test-fixtures"))
            }
        }

        tasks.named<Jar>("jar") {
            from(rootProject.file("../LICENSE")) {
                into("META-INF")
            }
        }

        dependencies {
            "testImplementation"(platform("org.junit:junit-bom:5.13.4"))
            "testImplementation"("org.junit.jupiter:junit-jupiter")
            "testRuntimeOnly"("org.junit.platform:junit-platform-launcher")
        }
    }
}
