"""Run FFPR release operations with the account already used for Git pushes."""

import argparse
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys


OWNER = "bladestorm360"
REPO = f"{OWNER}/FFPRCore-Screen-Reader"
REMOTE = "FFPRCore-Screen-Reader"
GIT_URL = f"https://github.com/{REPO}.git"
REPO_ID = 1414637134


def git_environment():
    env = {
        key: value for key, value in os.environ.items()
        if key not in {"DEBUG", "GH_DEBUG", "GH_TOKEN", "GITHUB_TOKEN"}
        and not key.startswith(("GIT_TRACE", "GCM_TRACE"))
    }
    env.update(GIT_TERMINAL_PROMPT="0", GCM_INTERACTIVE="never")
    return env


def github_environment():
    env = git_environment()
    remote = subprocess.run(
        ["git", "remote", "get-url", "--push", REMOTE],
        capture_output=True, text=True, env=env, timeout=10,
    )
    if remote.returncode or remote.stdout.strip() != GIT_URL:
        raise ValueError("Run this command from the checkout with the established FFPR Git remote.")
    credential = subprocess.run(
        ["git", "credential", "fill"], input=f"url={GIT_URL}\n\n",
        capture_output=True, text=True, env=env, timeout=25,
    )
    if credential.returncode:
        raise ValueError("Git could not supply an existing credential for the FFPR remote.")
    fields = dict(line.split("=", 1) for line in credential.stdout.splitlines() if "=" in line)
    if fields.get("protocol") != "https" or fields.get("host") != "github.com" or not fields.get("password"):
        raise ValueError("Git did not provide a credential for the established GitHub host.")
    # Only child GitHub CLI processes receive this value. Keep the Git helper's
    # response out of terminal output, release records and CLI configuration.
    env.update(GH_TOKEN=fields["password"], GH_HOST="github.com", GH_PROMPT_DISABLED="1", GH_NO_UPDATE_NOTIFIER="1")
    return env


def gh_command(exe, env, args, timeout=120):
    result = subprocess.run(
        [exe, *args], env=env, capture_output=True, text=True, encoding="utf-8",
        errors="replace", timeout=timeout,
    )
    token = env["GH_TOKEN"]
    if result.returncode:
        message = result.stderr.replace(token, "[redacted]").strip()
        raise ValueError(message or "GitHub CLI returned an error.")
    return result.stdout.replace(token, "[redacted]")


def verify_account(exe, env):
    account = json.loads(gh_command(exe, env, ["api", "user"], timeout=40))
    repo = json.loads(gh_command(exe, env, ["api", f"repos/{REPO}"], timeout=40))
    if account.get("login", "").casefold() != OWNER or repo.get("id") != REPO_ID:
        raise ValueError("The saved Git credential does not match the established FFPR owner and repository.")
    if repo.get("private") or repo.get("default_branch") != "master" or not repo.get("permissions", {}).get("push"):
        raise ValueError("GitHub did not report push access to the expected public FFPR repository.")


def tag_name(value):
    if not re.fullmatch(r"v\d+\.\d+(?:\.\d+)?", value):
        raise argparse.ArgumentTypeError("Use a version tag such as v1.2.")
    return value


def release_metadata(exe, env, tag):
    query = ["release", "view", tag, "--repo", REPO, "--json", "databaseId", "--jq", ".databaseId"]
    release_id = gh_command(exe, env, query).strip()
    if not release_id.isdecimal():
        raise ValueError("GitHub did not return a release ID.")
    return gh_command(exe, env, ["api", f"repos/{REPO}/releases/{release_id}"])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--gh", type=Path, help="Path to the installed GitHub CLI when it is outside PATH.")
    commands = parser.add_subparsers(dest="operation", required=True)
    commands.add_parser("check", help="Verify the saved account and expected repository permissions.")
    commands.add_parser("inventory", help="Print the existing GitHub releases and their asset metadata.")
    commands.add_parser("view", help="Print metadata for a draft or published release.").add_argument("tag", type=tag_name)
    draft = commands.add_parser("draft", help="Upload packages as a draft on an existing version tag.")
    draft.add_argument("tag", type=tag_name)
    draft.add_argument("--title", required=True)
    draft.add_argument("--notes-file", type=Path, required=True)
    draft.add_argument("--asset", type=Path, action="append", required=True)
    download = commands.add_parser("download", help="Download a release asset for hash comparison.")
    download.add_argument("tag", type=tag_name)
    download.add_argument("--dir", type=Path, required=True)
    download.add_argument("--pattern", required=True)
    commands.add_parser("publish", help="Publish a verified draft as Latest.").add_argument("tag", type=tag_name)
    args = parser.parse_args()

    try:
        exe = str(args.gh.resolve()) if args.gh else shutil.which("gh")
        if not exe or not Path(exe).is_file():
            raise ValueError("The GitHub CLI is unavailable. Supply the path to the installed executable with --gh.")
        env = github_environment()
        verify_account(exe, env)
        if args.operation == "check":
            print(f"The existing Git account has push access to {REPO} through the GitHub Releases API.")
            return 0
        if args.operation == "inventory":
            command = ["api", f"repos/{REPO}/releases", "--paginate", "--slurp"]
        elif args.operation == "view":
            print(release_metadata(exe, env, args.tag), end="")
            return 0
        elif args.operation == "draft":
            assets = [path.resolve(strict=True) for path in args.asset]
            command = ["release", "create", args.tag, "--repo", REPO, "--verify-tag", "--draft",
                       "--title", args.title, "--notes-file", str(args.notes_file.resolve(strict=True)),
                       *map(str, assets)]
        elif args.operation == "download":
            command = ["release", "download", args.tag, "--repo", REPO, "--pattern", args.pattern,
                       "--dir", str(args.dir.resolve())]
        else:
            draft = json.loads(release_metadata(exe, env, args.tag))
            if draft.get("tag_name") != args.tag or not draft.get("draft") or draft.get("prerelease"):
                raise ValueError("Only the requested stable draft can be made Latest.")
            command = ["release", "edit", args.tag, "--repo", REPO, "--draft=false", "--latest"]
        print(gh_command(exe, env, command), end="")
        return 0
    except subprocess.TimeoutExpired:
        print("The Git or GitHub release command timed out.", file=sys.stderr)
    except (OSError, ValueError) as error:
        print(f"GitHub release command failed. {error}", file=sys.stderr)
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
