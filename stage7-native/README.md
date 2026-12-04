# Native ARM64 Lab — Stage 7 build subset

This directory contains the native C interpreter and UIKit host from Stage 7, with reproducible synthetic guest fixtures and 19 native/host unit tests. The full Stage 7 ZIP also contains Python reference-emulator and IPA inspection tests, not included in this CI subset. No third-party IPA, bank code or credentials are included.

Run locally with bash test.sh. Codemagic's native-emulator-lab workflow builds an unsigned simulator app with a current Xcode. The separate native-emulator-ios12 workflow requires an available Xcode 15.4 machine and produces an unsigned device IPA, not an installable signed app. The latter checks the plist deployment target, ARM64 architecture, Mach-O build metadata and bundled fixtures. No actual device or simulator UI test has been performed. Signing and device validation are separate.

Only the two synthetic static Mach-O programs are supported. This is not a complete iOS emulator or a way to run arbitrary newer IPAs. No JIT, web view, dynamic linker or Apple framework emulation is provided.
