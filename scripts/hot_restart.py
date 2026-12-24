#!/usr/bin/env python3

import sys
import urllib.error
import urllib.request

DEFAULT_URL = "http://192.168.4.1/api/restart"


def main() -> int:
    url = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_URL
    request = urllib.request.Request(
        url,
        data=b"",
        method="POST",
        headers={"Accept": "application/json"},
    )
    try:
        opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))
        with opener.open(request, timeout=5) as response:
            status = response.status
            body = response.read().decode("utf-8", "replace")
    except urllib.error.HTTPError as error:
        body = error.read().decode("utf-8", "replace")
        print(f"HTTP {error.code}: {body.strip()}", file=sys.stderr)
        return 1
    except Exception as error:
        print(f"无法连接设备：{error}", file=sys.stderr)
        print("请确认电脑已连接 NezhaCyber，或使用 PORTAL_URL 指定地址。", file=sys.stderr)
        return 1

    print(f"HTTP {status}: {body.strip()}")
    return 0 if 200 <= status < 300 else 1


if __name__ == "__main__":
    raise SystemExit(main())
