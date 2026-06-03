// Root build script — plugin DSL only.
// All real build configuration lives in `android/build.gradle.kts`.
plugins {
    alias(libs.plugins.android.library) apply false
    alias(libs.plugins.kotlin.android) apply false
    alias(libs.plugins.vanniktech.publish) apply false
    alias(libs.plugins.dokka) apply false
}
