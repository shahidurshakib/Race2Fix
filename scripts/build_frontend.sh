#!/usr/bin/env bash
# Only needed after editing frontend/src; a built app.js is included.
cd "$(dirname "$0")/../frontend" && npx --yes esbuild@0.25.0 src/main.tsx --bundle --minify --define:process.env.NODE_ENV='"production"' --outfile=dist/app.js
