#!/bin/bash
# Names a CI build for V:R; called by build.yml after 1.13's naming, whose
# values it overrides in the versions.env given as $1.
# Version: a vr-* release tag without "vr-", else dev-<commit date>.
# 1.13 tags never name a build.
set -eu
ENV_FILE=$1
TAG=${VR_INPUT_TAG:-}
if [[ -z "$TAG" && "$GITHUB_REF_TYPE" == tag && "$GITHUB_REF_NAME" == vr-* ]]; then
  TAG=$GITHUB_REF_NAME
fi
if [[ -n "$TAG" && "$TAG" != vr-* ]]; then
  echo "::error::Release tags start with vr-, not $TAG"; exit 1
fi
if [[ -n "$TAG" ]]; then
  VERSION=${TAG#vr-}
else
  VERSION=dev-$(TZ=UTC0 git log -1 --date=format-local:%Y.%m.%d --format=%cd "$GITHUB_SHA")
fi
VERSION=${VERSION:0:15}

# newest 1.13 commit in this build; 1.13 is no remote on the runner
BASE_113=unknown
if git fetch --quiet --filter=tree:0 --no-tags https://github.com/1dot13/source.git master; then
  BASE_113=$(git merge-base "$GITHUB_SHA" FETCH_HEAD | cut -c1-9)
else
  echo "::warning::1.13's master could not be fetched"
fi

CODENAME=$(tr -d '\r\n' < "$(dirname "$0")/codename.txt")
INFO="$VERSION${CODENAME:+ ($CODENAME)} ${GITHUB_SHA:0:9} on 1.13 $BASE_113"

printf '\nGAME_VERSION=%s\nGAME_BUILD_INFORMATION=%s\nVR_TAG=%s\nVR_BASE_113=%s\n' \
  "$VERSION" "${INFO:0:255}" "$TAG" "$BASE_113" >> "$ENV_FILE"
cat "$ENV_FILE"
