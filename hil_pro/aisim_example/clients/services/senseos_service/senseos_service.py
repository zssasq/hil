#!/usr/bin/env python3
"""
HTTP 封装 senseos 相关命令行工具（FastAPI + uvicorn）。

POST /fm，JSON 体字段：
  id (int|str, 必填): 故障 ID，对应 -i
  obj (int|str, 必填): 故障对象，对应 -o
  status (int, 可选): 0 恢复 / 1 产生，对应 -s
  period (int, 可选): 周期毫秒，对应 -p（周期注入）

"""

from __future__ import annotations

import argparse
import os
import subprocess
import sys
from typing import Any, Dict, List, Optional, Union

import uvicorn
from fastapi import FastAPI, HTTPException
from fastapi.responses import JSONResponse
from pydantic import BaseModel, Field
from starlette.concurrency import run_in_threadpool

DEFAULT_HOST = "0.0.0.0"
DEFAULT_PORT = 8765


class FmFaultRequest(BaseModel):
    id: Union[int, str] = Field(..., description="故障 ID")
    obj: Union[int, str] = Field(..., description="故障对象")
    status: Optional[int] = Field(1, description="0 恢复 / 1 产生")
    period: Optional[int] = Field(None, description="周期（毫秒）")


def _build_fm_cmd(body: Dict[str, Any]) -> List[str]:
    if body.get("id") is None or body.get("obj") is None:
        raise ValueError("JSON 需包含 id 与 obj")
    cmd: List[str] = ["senseos", "fm", "-i", str(body["id"]), "-o", str(body["obj"])]
    if body.get("status") is not None:
        cmd.extend(["-s", str(int(body["status"]))])
    if body.get("period") is not None:
        cmd.extend(["-p", str(int(body["period"]))])
    return cmd


def _run_fm(cmd: List[str]) -> "subprocess.CompletedProcess[str]":
    return subprocess.run(
        cmd,
        capture_output=True,
        text=True,
        timeout=300,
        check=False,
    )


def create_app() -> FastAPI:
    app = FastAPI(title="senseos_http_service", version="1.0")

    @app.get("/")
    async def info() -> Dict[str, Any]:
        return {
            "ok": True,
            "service": "senseos_fm_http",
            "api": ["/fm"],
        }

    @app.post("/fm")
    async def fm_inject(req: FmFaultRequest) -> JSONResponse:
        body = req.model_dump()
        try:
            cmd = _build_fm_cmd(body)
            cmd_str = " ".join(cmd)
        except ValueError as e:
            raise HTTPException(status_code=400, detail=str(e)) from e
        try:
            proc = await run_in_threadpool(_run_fm, cmd)
        except FileNotFoundError:
            return JSONResponse(
                status_code=500,
                content={
                    "ok": False,
                    "error": "senseos_not_found",
                    "cmd": cmd_str,
                    "hint": "将 senseos 加入 PATH 或使用 --senseos-bin / SENSEOS_FM_BIN",
                },
            )
        except subprocess.TimeoutExpired:
            return JSONResponse(
                status_code=504,
                content={"ok": False, "error": "timeout", "cmd": cmd_str},
            )
        out = (proc.stdout or "").strip()
        err = (proc.stderr or "").strip()
        payload = {
            "ok": proc.returncode == 0,
            "returncode": proc.returncode,
            "cmd": cmd_str,
            "stdout": out,
            "stderr": err,
        }
        status = 200 if proc.returncode == 0 else 502
        return JSONResponse(status_code=status, content=payload)

    return app


def _parse_args() -> argparse.Namespace:
    env_host = os.environ.get("SENSEOS_HTTP_HOST", DEFAULT_HOST)
    env_port = int(os.environ.get("SENSEOS_HTTP_PORT", str(DEFAULT_PORT)))
    p = argparse.ArgumentParser(description="HTTP 封装 senseos 相关命令行工具（FastAPI）")
    p.add_argument("--host", default=env_host, help="监听地址（默认：环境变量或 %s）" % DEFAULT_HOST)
    p.add_argument("--port", type=int, default=env_port, help="监听端口（默认：环境变量或 %d）" % DEFAULT_PORT)
    return p.parse_args()


def main() -> None:
    args = _parse_args()
    app = create_app()
    print("senseos HTTP 服务 http://%s:%s" % (args.host, args.port), file=sys.stderr)
    uvicorn.run(app, host=args.host, port=args.port, log_level="info")


if __name__ == "__main__":
    main()
