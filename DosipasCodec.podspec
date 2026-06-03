Pod::Spec.new do |s|
  s.name             = 'DosipasCodec'
  s.version          = '1.0.0'
  s.summary          = 'UPER codec for UIC DOSIPAS dynamic (Level-2) frames.'
  s.description      = <<-DESC
    Swift wrapper + C bridge for UIC IRS 90918-9 DOSIPAS dynamic-frame
    (Level-2) UPER encoding. Pure-compute codec — no networking, no
    persistence, no key material handling. Conformance-tested against
    org.uic:barcode:1.4.20.
  DESC

  s.homepage         = 'https://github.com/tydung26/dosipas-codec'
  s.license          = { :type => 'Apache-2.0', :file => 'LICENSE' }
  s.authors          = { 'tydung26' => 'tydung26@users.noreply.github.com' }
  s.source           = { :git => 'https://github.com/tydung26/dosipas-codec.git', :tag => "v#{s.version}" }

  s.platform         = :ios, '13.0'
  s.swift_versions   = ['5.5', '5.6', '5.7', '5.8', '5.9']

  s.source_files     = 'ios/UicL2FrameBuilder.swift',
                       'ios/DosipasCodecError.swift',
                       'bridge/uic-bridge.{h,c}',
                       'generated/*.{h,c}'
  s.exclude_files    = 'bridge/include/uic-bridge.h'
  s.public_header_files = 'bridge/uic-bridge.h'
  s.module_map       = 'ios/module.modulemap'
  s.compiler_flags   = '-Wno-unused-parameter', '-Wno-unreachable-code',
                       '-Wno-cast-align', '-Wno-uninitialized-const-pointer'
  s.resource_bundles = { 'DosipasCodec' => ['ios/PrivacyInfo.xcprivacy'] }

  s.test_spec 'Tests' do |t|
    t.source_files = 'ios/Tests/**/*.swift'
    t.resource_bundles = { 'DosipasCodecTestFixtures' => ['ios/Tests/Fixtures/**/*'] }
  end
end
