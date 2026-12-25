#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "${repo_root}"

repo_url="${CI_PROJECT_URL:-https://gitlab.com/ctkqiang/nezhacyberwifisec}"
branch="${CI_DEFAULT_BRANCH:-main}"
readme_url="${repo_url}/-/blob/${branch}/README.md"
app_readme_url="${repo_url}/-/blob/${branch}/app/README.md"

rm -rf public
mkdir -p public
cp -R docs/. public/
cp -R assets public/assets

rewritten="$(mktemp)"
sed \
    -e "s|\.\./app/README\.md|${app_readme_url}|g" \
    -e "s|\.\./README\.md|${readme_url}|g" \
    -e "s|\.\./assets/|assets/|g" \
    public/index.html > "${rewritten}"
mv "${rewritten}" public/index.html
chmod 644 public/index.html

test -f public/index.html
test -f public/styles.css
test -f public/app.js
test -f public/screenshots/portal.png
test -f public/assets/wechat-donation.png
test -f public/install.html
test -f public/install.js
test -f public/vendor/esptool-js-0.8.0.js

find public -maxdepth 2 -type f | sort
