import com.vanniktech.maven.publish.AndroidSingleVariantLibrary
import com.vanniktech.maven.publish.SonatypeHost

plugins {
    alias(libs.plugins.android.library)
    alias(libs.plugins.kotlin.android)
    alias(libs.plugins.vanniktech.publish)
    alias(libs.plugins.dokka)
}

android {
    namespace = "io.github.tydung26.dosipas"
    compileSdk = 35
    ndkVersion = libs.versions.ndk.get()

    defaultConfig {
        minSdk = 21
        consumerProguardFiles("consumer-rules.pro")

        ndk {
            abiFilters += listOf("arm64-v8a", "armeabi-v7a", "x86", "x86_64")
        }

        externalNativeBuild {
            cmake {
                // asn1c output is pure C. Pulling libc++ runtime bloats the
                // .so 2-3x and may collide with consumer-app C++ runtimes.
                arguments += listOf("-DANDROID_STL=none")
                // Keep absolute build paths out of the binary — improves
                // reproducibility across maintainer hosts and CI runners.
                cFlags += listOf("-ffile-prefix-map=${rootDir.absolutePath}=.")
            }
        }
    }

    externalNativeBuild {
        cmake {
            path = file("CMakeLists.txt")
            version = "3.22.1"
        }
    }

    buildTypes {
        release {
            isMinifyEnabled = false
        }
    }

    packaging {
        // Keep debug symbols in v1.0.x so consumer crash reports remain
        // symbolicatable. Revisit if .so size becomes a concern.
        jniLibs.keepDebugSymbols += "**/*.so"
    }

    kotlinOptions {
        jvmTarget = "17"
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    // JVM-only unit tests for the Kotlin wrapper. End-to-end (incl. JNI
    // exec) is covered by the host C tests + the iOS Swift test; these
    // tests verify API shape, input validation, and JNI symbol-name
    // contract without loading the native library.
    testOptions {
        unitTests.isIncludeAndroidResources = false
        unitTests.isReturnDefaultValues = true
    }
}

dependencies {
    testImplementation("junit:junit:4.13.2")
}

mavenPublishing {
    publishToMavenCentral(SonatypeHost.CENTRAL_PORTAL, automaticRelease = true)

    // Signing is opt-in. Local publish (publishToMavenLocal) skips signing.
    // Phase 7 wires the GPG key via env / signing.gnupg.* properties; when
    // present, the sign tasks attach `.asc` artifacts and Central upload
    // proceeds. Until then, leave `signAllPublications()` off — calling it
    // unconditionally would force `publishToMavenLocal` to require a key.
    if (providers.gradleProperty("signingInMemoryKey").isPresent ||
        providers.gradleProperty("signing.keyId").isPresent ||
        providers.gradleProperty("signing.gnupg.keyName").isPresent) {
        signAllPublications()
    }

    // AndroidLibrary publications opt in explicitly to sources + Dokka jars.
    configure(
        AndroidSingleVariantLibrary(
            variant = "release",
            sourcesJar = true,
            publishJavadocJar = true,
        )
    )

    coordinates(
        groupId = "io.github.tydung26",
        artifactId = "dosipas-codec",
        version = "1.0.0",
    )

    pom {
        name.set("DOSIPAS Codec")
        description.set("UPER codec for UIC IRS 90918-9 DOSIPAS dynamic frames — Swift, Kotlin, C.")
        inceptionYear.set("2026")
        url.set("https://github.com/tydung26/dosipas-codec")

        licenses {
            license {
                name.set("Apache-2.0")
                url.set("https://www.apache.org/licenses/LICENSE-2.0.txt")
                distribution.set("repo")
            }
        }

        developers {
            developer {
                id.set("tydung26")
                name.set("tydung26")
                url.set("https://github.com/tydung26")
            }
        }

        scm {
            url.set("https://github.com/tydung26/dosipas-codec")
            connection.set("scm:git:https://github.com/tydung26/dosipas-codec.git")
            developerConnection.set("scm:git:ssh://git@github.com/tydung26/dosipas-codec.git")
        }
    }
}
