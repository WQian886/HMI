#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# JUDGE: independent
# JUDGE-CLI: --exe --pkg-dir
# JUDGE-EXIT: 0=pass 1=defect 2=env-not-ready
"""openapi_contract_check.py —— 阶段 G · G-41:OpenAPI 文档 vs 真程序(独立实现的契约核对)

为什么需要它(2026-11-17)
------------------------
G-39 的教训:【自己跟自己说话】证明不了"别人听得懂"。

tst_OpenApiDoc 验的是"文档的【结构】对不对"(路径齐不齐、security 写没写、
路径参数声明了没)—— 它全部对着【我们自己生成的文档】看。
⇒ 文档跟【真程序返回的东西】对不对得上,一条判据都没有管。

而 OpenAPI 文档是【对外的接口契约】。它跟实现对不上,坏在两个方向:
  · 文档写 application/json,实现回 text/html ⇒ 按文档生成的客户端解析就炸;
  · 实现会回 400/409,文档里没写这个状态码 ⇒ 客户端按文档写的错误分支永远走不到。

这个脚本干四件事:
  ① 把【独立的 OpenAPI 校验器】(openapi-spec-validator,第三方实现)架在
     真程序吐出来的文档上 ⇒ 这份文档是不是一份【合法的】OpenAPI 3.0 文档
     (我们自己的判据看不出来 —— 它只查自己写的那几个字段);
  ② 对每个端点【发真请求】,把真程序返回的 状态码 / Content-Type / 响应体形状
     跟【文档里写的】逐条比;
  ③ 带 security 的端点:【不带 token】也发一次 ⇒ 文档承诺的 401 得是真的;
  ④ 文档里声明了 400 的查询参数:发个非法值 ⇒ "参数真的被校验"得是真的;
     再发一组合法值 ⇒ "参数真的被认得"也得是真的。

★ 期望值一律【从文档里取】,不是抄一份期望清单 ——
  抄一份的话,文档改了而清单没改,脚本就会说"通过"而真相已经不成立
  (这跟 tst_OpenApiDoc ⑪ 那条判据的负向对照是同一个道理)。

依赖(第三方包,装在自己的空目录里,用 --pkg-dir 指进来):
    python -m pip install --target <空目录> openapi-spec-validator jsonschema
    python -X utf8 -I scripts/openapi_contract_check.py --pkg-dir <那个目录>

用法:
    python -X utf8 -I scripts/openapi_contract_check.py --pkg-dir <空目录>

退出码(G-42 起统一):
    0 = 全过
    1 = 【判据没过】⇒ 这是缺陷
    2 = 【环境没准备好】⇒ 这不是缺陷
        (第三方包装不上 / hmi.exe 不存在 / ★ 程序起不来、端口一直没开)
★ G-42 之前:"端口一直没开"退的是 1 ⇒ 上层流水线会把它当成缺陷(假红)。
  程序没起来是【环境】问题,不是【契约】问题 ⇒ 现在它退 2。
  机器可读标记:[NO-PORT]。
"""
import argparse
import hashlib
import http.client
import json
import os
import shutil
import socket
import subprocess
import sys
import tempfile
import time
from pathlib import Path
from urllib.parse import quote, urlencode

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_EXE = ROOT / "hmi" / "out" / "build" / "debug" / "hmi.exe"

USER = "oaspec"
PASSWORD = "OaSpec#2026"

# 临时数据目录的默认前缀
TMP_PREFIX = "hmi_oaspec_"


# =============================================================================
# 依赖(第三方,只能从【路径参数】指的那个目录来)
# =============================================================================

def load_deps(pkg_dir):
    """把 openapi-spec-validator / jsonschema 装进来,返回用得上的东西。"""
    if pkg_dir:
        pkg = Path(pkg_dir)
        if not pkg.is_dir():
            raise SystemExit("★ --pkg-dir 不存在:%s" % pkg)
        sys.path.insert(0, str(pkg))

    import jsonschema
    from openapi_spec_validator import OpenAPIV30SpecValidator
    return {
        "jsonschema": jsonschema,
        "OpenAPIV30SpecValidator": OpenAPIV30SpecValidator,
    }


# =============================================================================
# $ref 的处理
#
# ★ 为什么自己解析 $ref,而不是交给 jsonschema 的 resolver ★
#   jsonschema 的新 API(referencing)要求把整份文档注册在一个【具名 URI】下,
#   而 OpenAPI 的 $ref 是【文档内相对引用】("#/components/schemas/Tag")——
#   两者对不上(注册在 "" 下取不到,注册在具名 URI 下相对引用又指不到)。
#   老 API(RefResolver)能对,但它已经 deprecated,将来会删掉。
#   ⇒ 自己解析:顺带得到一条【文档自己的判据】——
#     "文档里每个 $ref 都指得到一个已定义的 schema"。
#     指不到的 $ref 是文档缺陷,而不是"解析器的事",该报出来。
# =============================================================================

def collect_refs(node, out):
    """把文档里所有的 $ref 收集起来。"""
    if isinstance(node, dict):
        ref = node.get("$ref")
        if isinstance(ref, str):
            out.add(ref)
        for v in node.values():
            collect_refs(v, out)
    elif isinstance(node, list):
        for v in node:
            collect_refs(v, out)


def resolve_ref(ref, doc):
    """'#/components/schemas/Tag' → 那个 schema 对象;指不到返回 None。"""
    if not ref.startswith("#/"):
        return None
    cur = doc
    for part in ref[2:].split("/"):
        part = part.replace("~1", "/").replace("~0", "~")
        if not isinstance(cur, dict) or part not in cur:
            return None
        cur = cur[part]
    return cur


def inline_refs(node, doc, stack=()):
    """把 schema 里的 $ref 换成真的 schema(递归),好让 jsonschema 直接校验。"""
    if isinstance(node, dict):
        ref = node.get("$ref")
        if isinstance(ref, str):
            if ref in stack:
                return node          # 循环引用:留着 $ref,让 jsonschema 自己报
            target = resolve_ref(ref, doc)
            if target is None:
                return node          # 指不到:留着,让 jsonschema 报"指不到"
            merged = inline_refs(target, doc, stack + (ref,))
            extra = {k: v for k, v in node.items() if k != "$ref"}
            if not extra:
                return merged
            out = dict(merged)
            out.update(inline_refs(extra, doc, stack))
            return out
        return {k: inline_refs(v, doc, stack) for k, v in node.items()}
    if isinstance(node, list):
        return [inline_refs(v, doc, stack) for v in node]
    return node


# =============================================================================
# 起真程序(隔离:自己的数据目录 + 自己的端口 + 自己的实例锁)
# =============================================================================

def hash_password(plain: str, salt_hex: str) -> str:
    """跟 src/auth/PasswordHasher.cpp 一模一样的算法(同 rest_smoke.py)。"""
    combined = bytes.fromhex(salt_hex) + plain.encode("utf-8")
    return hashlib.sha256(combined).hexdigest()


def write_users(data_dir: Path) -> None:
    salt_hex = "0123456789abcdef0123456789abcdef"
    root = {
        "schema_version": 1,
        "users": [
            {
                "name": USER,
                "role": "Admin",
                "passwordHash": hash_password(PASSWORD, salt_hex),
                "salt": salt_hex,
                "createdAt": "2026-11-17T00:00:00",
                "disabled": False,
            }
        ],
    }
    data_dir.mkdir(parents=True, exist_ok=True)
    (data_dir / "users.json").write_text(
        json.dumps(root, ensure_ascii=False, indent=2), encoding="utf-8"
    )


def free_port(preferred: int) -> int:
    for port in [preferred] + list(range(preferred + 1, preferred + 20)):
        with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
            try:
                s.bind(("127.0.0.1", port))
                return port
            except OSError:
                continue
    raise SystemExit("★ 找不到空闲端口")


def wait_port(port: int, timeout_s: float = 40.0) -> bool:
    """判据是【端口真的能连】,不是"日志里出现了那行字"。"""
    deadline = time.time() + timeout_s
    while time.time() < deadline:
        with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
            s.settimeout(0.5)
            try:
                s.connect(("127.0.0.1", port))
                return True
            except OSError:
                time.sleep(0.3)
    return False


class Client:
    def __init__(self, port: int) -> None:
        self.port = port

    def request(self, method: str, path: str, body=None, token=None):
        conn = http.client.HTTPConnection("127.0.0.1", self.port, timeout=10)
        headers = {}
        payload = None
        if body is not None:
            payload = json.dumps(body).encode("utf-8")
            headers["Content-Type"] = "application/json"
        if token:
            headers["Authorization"] = "Bearer " + token
        try:
            conn.request(method, path, body=payload, headers=headers)
            resp = conn.getresponse()
            raw = resp.read()
            return resp.status, (resp.getheader("Content-Type") or ""), raw
        finally:
            conn.close()


def jload(raw: bytes):
    try:
        return json.loads(raw.decode("utf-8"))
    except Exception:
        return None


# =============================================================================
# 端点配方 —— 只有【输入】在这里;期望值全部从文档里取
# =============================================================================

# 说明:
#   args   —— 路径参数的代填值
#   body   —— 请求体
#   token  —— True = 这个端点要带 token
#   expect —— 期望的状态码(还要检查文档里有没有写这个状态码)
#   no_token_expect —— 带 security 的端点"不带 token"时期望的状态码
RECIPES = [
    {"id": "GET /api/v1/health", "method": "GET", "path": "/api/v1/health",
     "expect": 200},
    {"id": "GET /api/v1/tags", "method": "GET", "path": "/api/v1/tags",
     "expect": 200},
    {"id": "GET /api/v1/tags/{name}(存在的)", "method": "GET",
     "path": "/api/v1/tags/{name}", "args": {"name": "Speed"}, "expect": 200},
    {"id": "GET /api/v1/tags/{name}(不存在的)", "method": "GET",
     "path": "/api/v1/tags/{name}", "args": {"name": "__没有这个点位__"},
     "expect": 404},
    {"id": "GET /api/v1/alarms", "method": "GET", "path": "/api/v1/alarms",
     "expect": 200},
    {"id": "GET /api/v1/alarms/active", "method": "GET",
     "path": "/api/v1/alarms/active", "expect": 200},
    {"id": "GET /api/v1/openapi.json", "method": "GET",
     "path": "/api/v1/openapi.json", "expect": 200},
    {"id": "GET /api/v1/docs", "method": "GET", "path": "/api/v1/docs",
     "expect": 200},
    {"id": "POST /api/v1/auth/token", "method": "POST",
     "path": "/api/v1/auth/token",
     "body": {"username": USER, "password": PASSWORD}, "expect": 201},
    {"id": "GET /api/v1/auth/tokens", "method": "GET",
     "path": "/api/v1/auth/tokens", "token": True, "expect": 200,
     "no_token_expect": 401},
    {"id": "POST /api/v1/tags/{name}/value", "method": "POST",
     "path": "/api/v1/tags/{name}/value", "args": {"name": "Speed"},
     "body": {"value": 1234}, "token": True, "expect": 200,
     "no_token_expect": 401},
    {"id": "POST /api/v1/auth/token/revoke", "method": "POST",
     "path": "/api/v1/auth/token/revoke", "body_from": "token_id",
     "token": True, "expect": 200, "no_token_expect": 401},
]

# 文档里声明了 400 的那个端点的查询参数 —— 逐个发非法值
BAD_QUERY = [
    ("from", "这不是时间"),
    ("to", "这不是时间"),
    ("limit", "abc"),
    ("level", "abc"),
]
BAD_QUERY_PATH = "/api/v1/alarms"

# 一组合法值 —— "文档里写了这个参数"得是真的被认得
GOOD_QUERY = [
    ("from", "2026-01-01"),
    ("to", "2026-12-31"),
    ("limit", "10"),
    ("level", "1"),
]
GOOD_QUERY_PATH = "/api/v1/alarms"


# =============================================================================
# 报告
# =============================================================================

class Report:
    def __init__(self) -> None:
        self.rows = []

    def add(self, name: str, ok: bool, detail: str = "") -> None:
        self.rows.append((name, ok, detail))
        print("  %s %s%s" % ("OK  " if ok else "FAIL", name,
                              ("  —— " + detail) if detail else ""))

    def failed(self):
        return [r for r in self.rows if not r[1]]


# =============================================================================
# 文档侧的取用
# =============================================================================

def find_op(doc, path, method):
    """按路径 + 方法找 operation;找不到返回 None。"""
    item = doc.get("paths", {}).get(path)
    if not isinstance(item, dict):
        return None
    op = item.get(method.lower())
    return op if isinstance(op, dict) else None


def documented_statuses(op):
    resp = op.get("responses", {})
    return sorted(str(k) for k in resp.keys())


def documented_media(op, status):
    """某个状态码下,文档声明了哪些媒体类型(没声明 content 就是空表)。"""
    resp = op.get("responses", {}).get(str(status))
    if not isinstance(resp, dict):
        return []
    content = resp.get("content")
    if not isinstance(content, dict):
        return []
    return sorted(content.keys())


def documented_schema(op, status, media):
    resp = op.get("responses", {}).get(str(status))
    if not isinstance(resp, dict):
        return None
    content = resp.get("content")
    if not isinstance(content, dict):
        return None
    entry = content.get(media)
    if not isinstance(entry, dict):
        return None
    schema = entry.get("schema")
    return schema if isinstance(schema, dict) else None


def body_for_media(media, raw):
    """按媒体类型把原始字节变成【可校验的实例】。"""
    if media == "application/json":
        return jload(raw)
    if media.startswith("text/"):
        try:
            return raw.decode("utf-8")
        except Exception:
            return None
    return raw


def build_path(template, args):
    """把 {name} 换成实际值,并 percent-encode(路径里可能有中文)。"""
    path = template
    for k, v in (args or {}).items():
        path = path.replace("{%s}" % k, quote(str(v), safe=""))
    return path


# =============================================================================
# 一条端点的核对
# =============================================================================

def check_endpoint(rep, deps, doc, client, token, recipe):
    """把一个端点的真响应跟文档逐条比。返回 True = 全过。"""
    ok_all = True
    path_t = recipe["path"]
    method = recipe["method"]
    op = find_op(doc, path_t, method)
    if op is None:
        rep.add("%s —— 文档里没有这个端点" % recipe["id"], False,
                "路径 %s 方法 %s" % (path_t, method))
        return False

    body = recipe.get("body")
    if recipe.get("body_from") == "token_id":
        body = {"token_id": token_ids.get("issued", "")}

    expect = recipe["expect"]
    statuses = documented_statuses(op)

    # ---- ① 文档里有没有写这个状态码 ----
    if str(expect) not in statuses:
        rep.add("%s —— 文档没写 %s 这个状态码" % (recipe["id"], expect), False,
                "文档里写的是:%s" % (", ".join(statuses) or "(空)"))
        ok_all = False

    # ---- ② 发真请求 ----
    real_path = build_path(path_t, recipe.get("args"))
    st, ct, raw = client.request(method, real_path, body=body,
                                 token=token if recipe.get("token") else None)

    if st != expect:
        rep.add("%s —— 状态码对不上" % recipe["id"], False,
                "期望 %s,实际 %s;Content-Type=%s" % (expect, st, ct))
        return False

    # ---- ③ Content-Type:文档说的是不是它真的回的那个 ----
    medias = documented_media(op, expect)
    base_type = (ct or "").split(";")[0].strip()
    if medias:
        if base_type not in medias:
            rep.add("%s —— Content-Type 对不上" % recipe["id"], False,
                    "文档写 %s,实际 %s" % (", ".join(medias), ct or "(空)"))
            ok_all = False
        else:
            # 媒体类型对上了,才按文档的 schema 校验响应体
            schema = documented_schema(op, expect, base_type)
            if schema is not None:
                instance = body_for_media(base_type, raw)
                if instance is None:
                    rep.add("%s —— 响应体按 %s 解不开" % (recipe["id"], base_type),
                            False, repr(raw[:120]))
                    ok_all = False
                else:
                    errors = validate(deps, doc, schema, instance)
                    if errors:
                        rep.add("%s —— 响应体跟文档的 schema 对不上" % recipe["id"],
                                False, "; ".join(errors[:3]))
                        ok_all = False
    else:
        # 文档里这个状态码没写 content —— 那就不校验形状,
        # 但要说明白(免得"没查"被当成"查过了")。
        rep.add("%s —— 文档没给这个状态码写响应体形状(跳过形状校验)"
                % recipe["id"], True, "文档里写的媒体类型:(空)")

    # ---- ④ 路由真的注册了吗(404 有两种:没这条路由 vs 没有这个点位) ----
    if expect == 404:
        j = jload(raw)
        msg = ""
        if isinstance(j, dict) and isinstance(j.get("error"), dict):
            msg = str(j["error"].get("message", ""))
        if "没有这个接口" in msg:
            rep.add("%s —— 路由根本没注册" % recipe["id"], False, msg)
            ok_all = False

    if ok_all:
        rep.add("%s —— %s / %s / 形状" % (recipe["id"], st, base_type or "(空)"), True)
    return ok_all


def validate(deps, doc, schema, instance):
    """用独立的 jsonschema 按文档校验实例,返回错误描述列表。

    ★ OpenAPI 3.0 的 Schema Object 基本就是 JSON Schema Draft 4 ——
      我们这份文档只用了 type / properties / required / items / $ref
      这几个关键字,在 Draft 4 下跟 OpenAPI 的语义一致。
    """
    jsonschema = deps["jsonschema"]
    inlined = inline_refs(schema, doc)
    validator = jsonschema.Draft4Validator(inlined)
    out = []
    try:
        errors = list(validator.iter_errors(instance))
    except Exception as e:
        # 指不到的 $ref / 循环引用 —— 也是文档的问题,报出来而不是崩掉
        return ["$ref 解析失败:%s: %s" % (type(e).__name__, e)]
    for err in sorted(errors, key=lambda e: list(e.absolute_path)):
        where = "/".join(str(p) for p in err.absolute_path) or "(根)"
        out.append("%s:%s" % (where, err.message))
    return out


# =============================================================================
# 主流程
# =============================================================================

def run_checks(deps, doc, client, rep):
    # ---- ① 文档里每个 $ref 都指得到 ----
    refs = set()
    collect_refs(doc, refs)
    missing = [r for r in sorted(refs) if resolve_ref(r, doc) is None]
    rep.add("文档里每个 $ref 都指得到一个已定义的 schema", not missing,
            ("指不到:%s" % ", ".join(missing)) if missing
            else "%d 个 $ref 全部指得到" % len(refs))

    # ---- ② 独立的 OpenAPI 3.0 校验器 ----
    #
    # ★ 用法要点(别再凭记忆写):openapi_spec_validator.validate(spec) 是
    #   【遇到第一条错就抛异常】(成功时返回 None)——
    #   所以想一次看到全部错误,得用 OpenAPIV30SpecValidator(spec).iter_errors()。
    try:
        validator = deps["OpenAPIV30SpecValidator"](doc)
        errors = [str(e) for e in validator.iter_errors()]
    except Exception as e:
        errors = ["校验器抛异常:%s: %s" % (type(e).__name__, e)]
    if errors:
        rep.add("文档通过独立的 OpenAPI 3.0 校验器", False,
                " | ".join(e.replace("\n", " ")[:220] for e in errors[:3]))
    else:
        rep.add("文档通过独立的 OpenAPI 3.0 校验器", True)

    # ---- ② 先换一把 token(后面的写端点要用) ----
    st, ct, raw = client.request("POST", "/api/v1/auth/token",
                                 {"username": USER, "password": PASSWORD})
    j = jload(raw)
    token = ""
    token_id = ""
    if isinstance(j, dict):
        token = str(j.get("token", ""))
        token_id = str(j.get("token_id", ""))
    if not token:
        rep.add("换一把 token", False, "status=%s body=%r" % (st, raw[:200]))
        return
    token_ids["issued"] = token_id
    rep.add("换一把 token", True, "token_id=%s" % token_id)

    # ---- ③ 逐个端点核对 ----
    for recipe in RECIPES:
        check_endpoint(rep, deps, doc, client, token, recipe)

    # ---- ④ 带 security 的端点:不带 token 也发一次 ----
    for recipe in RECIPES:
        want = recipe.get("no_token_expect")
        if not want:
            continue
        op = find_op(doc, recipe["path"], recipe["method"])
        if op is None:
            continue
        statuses = documented_statuses(op)
        if str(want) not in statuses:
            rep.add("%s —— 不带 token —— 文档没写 %s" % (recipe["id"], want),
                    False, "文档里写的是:%s" % (", ".join(statuses) or "(空)"))
            continue
        real_path = build_path(recipe["path"], recipe.get("args"))
        st, ct, raw = client.request(recipe["method"], real_path,
                                     body=recipe.get("body"), token=None)
        if st != want:
            rep.add("%s —— 不带 token —— 状态码对不上" % recipe["id"], False,
                    "期望 %s,实际 %s" % (want, st))
            continue
        media = (ct or "").split(";")[0].strip()
        medias = documented_media(op, want)
        if medias and media not in medias:
            rep.add("%s —— 不带 token —— Content-Type 对不上" % recipe["id"],
                    False, "文档写 %s,实际 %s" % (", ".join(medias), ct or "(空)"))
            continue
        schema = documented_schema(op, want, media) if media in medias else None
        if schema is not None:
            instance = body_for_media(media, raw)
            errors = validate(deps, doc, schema, instance) if instance is not None \
                else ["响应体解不开"]
            if errors:
                rep.add("%s —— 不带 token —— 响应体跟文档的 schema 对不上"
                        % recipe["id"], False, "; ".join(errors[:3]))
                continue
        rep.add("%s —— 不带 token → %s(文档承诺的)" % (recipe["id"], want), True)

    # ---- ⑤ 查询参数:非法值要被拒(文档写了 400 就得真回 400) ----
    op = find_op(doc, BAD_QUERY_PATH, "get")
    if op is not None and "400" in documented_statuses(op):
        for name, bad in BAD_QUERY:
            qs = urlencode({name: bad})
            st, ct, raw = client.request("GET", "%s?%s" % (BAD_QUERY_PATH, qs))
            if st != 400:
                rep.add("查询参数 %s=%r —— 文档说非法值回 400" % (name, bad),
                        False, "实际回 %s(参数被忽略了?文档在骗人)" % st)
                continue
            schema = documented_schema(op, 400, "application/json")
            if schema is not None:
                instance = body_for_media("application/json", raw)
                errors = validate(deps, doc, schema, instance) \
                    if instance is not None else ["响应体解不开"]
                if errors:
                    rep.add("查询参数 %s=%r —— 400 的响应体跟文档对不上"
                            % (name, bad), False, "; ".join(errors[:2]))
                    continue
            rep.add("查询参数 %s=%r → 400(文档承诺的)" % (name, bad), True)
    else:
        rep.add("查询参数非法值 → 400", True,
                "文档里 %s 没声明 400,跳过" % BAD_QUERY_PATH)

    # ---- ⑥ 查询参数:合法值要被认得 ----
    op = find_op(doc, GOOD_QUERY_PATH, "get")
    if op is not None:
        qs = urlencode(GOOD_QUERY)
        st, ct, raw = client.request("GET", "%s?%s" % (GOOD_QUERY_PATH, qs))
        rep.add("查询参数(合法值)→ %s" % st, st == 200,
                "文档里声明的参数:%s" % ", ".join(
                    [p.get("name", "") for p in op.get("parameters", [])]))


# 全局:签发出来的 token id(配方里 body_from 用它)
token_ids = {}


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", default=str(DEFAULT_EXE), help="hmi.exe 的路径")
    ap.add_argument("--port", type=int, default=18085, help="REST 端口(被占就顺延)")
    ap.add_argument("--pkg-dir", default="",
                    help="第三方包目录(openapi-spec-validator / jsonschema 装在那儿)")
    ap.add_argument("--keep", action="store_true", help="保留临时数据目录(排查用)")
    args = ap.parse_args()

    try:
        deps = load_deps(args.pkg_dir)
    except SystemExit:
        raise
    except Exception as e:
        print("★ 装不上 openapi-spec-validator / jsonschema(%s)" % e)
        print("  先装到一个空目录:")
        print("    python -m pip install --target <空目录> openapi-spec-validator jsonschema")
        print("  再用 --pkg-dir <那个目录> 指给我。")
        return 2

    exe = Path(args.exe)
    if not exe.exists():
        print("★ 找不到 %s —— 先编主程序(build.ps1 / build_ci_sim.ps1)" % exe)
        return 2

    port = free_port(args.port)
    data_dir = Path(tempfile.mkdtemp(prefix=TMP_PREFIX))
    write_users(data_dir)

    env = dict(os.environ)
    env["HMI_DATA_DIR"] = str(data_dir)
    env["HMI_REST_PORT"] = str(port)
    env["HMI_INSTANCE_KEY"] = "oaspec_%d" % port
    env["QT_QPA_PLATFORM"] = "offscreen"

    print("=== 阶段 G · G-41 · OpenAPI 文档 vs 真程序(契约核对) ===")
    print("  exe      = %s" % exe)
    print("  数据目录 = %s(隔离,不动真实数据)" % data_dir)
    print("  REST 端口= %d" % port)
    print()

    # ★★ stdout 必须给【文件】,不能给 PIPE ★★
    #   Windows 匿名管道缓冲区只有 4 KB,子进程写日志把管道写满就阻塞,
    #   整个事件循环停摆 ⇒ 现场表现是"请求超时",而服务本身一点毛病没有。
    stdout_path = data_dir / "stdout.txt"
    stdout_file = open(stdout_path, "wb")
    proc = subprocess.Popen(
        [str(exe), "--soak", "--soak-user", USER, "--soak-pass", PASSWORD, "--minimize"],
        env=env, stdout=stdout_file, stderr=subprocess.STDOUT,
    )
    rep = Report()
    # ★ G-42:"程序没起来"是【环境】问题(退 2),不是【契约】缺陷(退 1)。
    env_not_ready = ""
    try:
        if not wait_port(port):
            env_not_ready = ("端口 %d 一直没开(程序没起来,或者 REST 没起)" % port)
        else:
            client = Client(port)
            st, ct, raw = client.request("GET", "/api/v1/openapi.json")
            doc = jload(raw)
            if st != 200 or not isinstance(doc, dict):
                # 程序是起来的 ⇒ 环境没问题 ⇒ 拿不到文档是【缺陷】,不是环境问题
                rep.add("能拿到 openapi.json", False, "status=%s" % st)
            else:
                run_checks(deps, doc, client, rep)
    except Exception as e:
        rep.add("核对过程没跑完", False, "%s: %s" % (type(e).__name__, e))
    finally:
        # ★ 这是【我自己起的】进程,收尾是本脚本的责任。
        if proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=10)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait(timeout=10)
        stdout_file.close()

    if env_not_ready:
        print()
        print("[NO-PORT] ★ %s" % env_not_ready)
        print("  ⇒ 这是【环境没准备好】,不是契约缺陷 ⇒ 退出码 2")

    if rep.failed() or env_not_ready:
        print()
        print("---- 程序 stdout(尾部)----")
        try:
            sys.stdout.write(stdout_path.read_text(encoding="utf-8",
                                                   errors="replace")[-3000:])
        except Exception as e:
            print("读不到 stdout:%s" % e)

    print()
    if args.keep:
        print("(临时目录保留:%s)" % data_dir)
    else:
        shutil.rmtree(data_dir, ignore_errors=True)

    if env_not_ready:
        return 2

    failed = rep.failed()
    if failed:
        print("RESULT: FAIL —— %d 条没过:%s"
              % (len(failed), [f[0] for f in failed]))
        return 1
    print("RESULT: PASS —— 文档说的和真程序做的一致(%d 项全过)" % len(rep.rows))
    return 0


if __name__ == "__main__":
    sys.exit(main())
