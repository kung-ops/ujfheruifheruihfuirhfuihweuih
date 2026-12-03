# IPA12 compatibility project

Experimental, unsigned, terminal-only development. This repository does not contain any banking IPA, credentials, or proprietary API implementation.

## Codemagic

Add this repository to Codemagic and select the **IPA12 native compatibility build** workflow. It runs the native C tests on the build Mac, compiles an ARM64 iOS 12-targeted static library, checks the object metadata and makes the library and reports downloadable as build artifacts. No code signing or App Store submission.

The initial source-level helper implements aligned allocation through posix_memalign, an older API. It exports ipa12_aligned_alloc, not an automatic binary interposer. For an authorized source build call that function and link the library; this is a real implementation of one small function, not a complete runtime or IPA conversion. The iOS object has not been executed on physical hardware. Current Xcode may reject the legacy deployment target; the build fails explicitly if it does.

The separate legacy unsigned source-build workflow requires Xcode 15.4 and the authorized app source. It is not expected to run without those prerequisites.

A complete modern IPA to iOS 12 conversion requires binary format translation, compatible implementations of all needed APIs/ABIs, and device validation. SwiftUI, Combine, CryptoKit and Swift Concurrency are not implemented here. No claim is made that arbitrary iOS apps can be converted.
