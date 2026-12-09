# Signing keys

Only the **public** key goes here: `signing-public-key.pem`. The release workflow checks
that the private key in the `release` environment matches it. Never commit a private key;
`.gitignore` blocks `*.key` and every `.pem` except this public one. See docs/release-signing.md.
