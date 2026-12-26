# Stops a production upload that did not come from ./deploy-prod.sh, such as the Upload button in
# VS Code with "env:prod" still selected. Building is always allowed.
import os
import sys

Import("env")  # noqa: F821 - provided by PlatformIO

uploading = any(str(t).startswith("upload") for t in COMMAND_LINE_TARGETS)  # noqa: F821
if env["PIOENV"] == "prod" and uploading and os.environ.get("DEPLOY_PROD") != "yes":  # noqa: F821
    sys.stderr.write(
        "\nThis would upload the PRODUCTION build. Use ./deploy-prod.sh in the repo root instead,\n"
        "or choose env:dev to test on a board.\n\n"
    )
    env.Exit(1)  # noqa: F821
