# Release signing

Releases are built by `.github/workflows/release.yml` when a tag `vX.Y.Z` is pushed.
The build job has no secrets. A second job, in the protected `release` environment,
signs the app and bootloader with the Secure Boot v2 key, verifies the signatures,
writes `manifest.json` (for OTA) and `SHA256SUMS`, and publishes the GitHub Release
with an SPDX SBOM. **The private key is never committed and never leaves GitHub's
secret store except into a temporary file that is shredded after signing.**

## One-time setup

1. **Create the key** on a trusted machine (RSA-3072, as configured in `firmware/sdkconfig.release`):

   ```sh
   espsecure.py generate_signing_key --version 2 --scheme rsa3072 secure_boot_signing_key.pem
   espsecure.py extract_public_key --version 2 --keyfile secure_boot_signing_key.pem signing-public-key.pem
   ```

   Keep an **offline backup** of `secure_boot_signing_key.pem` (e.g. encrypted USB stick
   and a password manager). Devices with secure boot only accept images signed with it:
   losing it means no more updates for those devices; leaking it means anyone can sign
   firmware for them.

2. **Protected environment**: GitHub > Settings > Environments > New environment `release`.
   - Required reviewers: yourself (every release waits for your approval).
   - Deployment branches and tags: tags matching `v*.*.*` only.

3. **Secret**: in that environment add `SECURE_BOOT_SIGNING_KEY` with the full contents
   of `secure_boot_signing_key.pem` (including the BEGIN/END lines). Do not add it as a
   repository secret.

4. **Pin the public key**: commit `signing-public-key.pem` as
   `firmware/keys/signing-public-key.pem`. The release fails if the secret's key does not
   match it, so a swapped secret cannot sign a release.

5. **Repository settings** (Settings > Code security): enable Dependabot alerts and security
   updates, and secret scanning with push protection where your plan offers it. Protect `main`
   (require pull requests and the CI and Security checks) and add a tag ruleset so only you
   can create `v*` tags.

## Making a release

```sh
git tag -s v0.1.0 -m "v0.1.0"   # signed tag recommended
git push origin v0.1.0
```

Approve the `release` deployment in the Actions tab. `firmware/secure_version` is the
anti-rollback counter: the eFuse holds 16 steps, so raise it only when a release fixes a
security problem and older versions must never run again.

## First flash of a device

Burning the key digest and enabling flash encryption is one-way. It gets its own guide
(`docs/flashing.md`) together with the device-side OTA code.
