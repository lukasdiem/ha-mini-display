# Security

Please report vulnerabilities privately via GitHub's "Report a vulnerability"
(Security tab) rather than in a public issue.

How the project protects devices and releases:
- Secure Boot v2 and flash encryption on release builds; images are signed in CI with a key
  kept in a protected environment that needs manual approval (docs/release-signing.md).
- Anti-rollback and automatic rollback of updates that fail to start.
- CI on every change: unit tests with sanitizers, clang-tidy (incl. CERT checks), cppcheck,
  secret scanning of the full history (gitleaks), a workflow audit (zizmor), and a weekly
  check of all firmware components against known CVEs (esp-idf-sbom). CodeQL and dependency
  review run once the repository is public.
- All GitHub Actions are pinned by commit SHA, workflows use least-privilege permissions,
  and toolchain images and downloads are pinned by digest or checksum.
