"""A canned Anthropic Messages API, for driving Claude Code in a test VM
without an account (tools/mock-messages-api.py PORT [LOG]).

First turn of a conversation: a Bash tool_use (`touch made-by-claude.txt`),
which makes Claude Code ask for permission. Once a tool_result comes back: a
short text answer, and the turn ends. Streams SSE when asked to.

In the guest: ANTHROPIC_BASE_URL=http://10.0.2.2:PORT and any
ANTHROPIC_API_KEY, approved in ~/.claude.json (customApiKeyResponses).
"""
import json, sys, time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

LOG = open(sys.argv[2] if len(sys.argv) > 2 else "/dev/stderr", "a")

def has_tool_result(body):
    for m in body.get("messages", []):
        c = m.get("content")
        if isinstance(c, list) and any(isinstance(b, dict) and b.get("type") == "tool_result" for b in c):
            return True
    return False

def wants_tools(body):
    return any(t.get("name") == "Bash" for t in body.get("tools", []) or [])

class H(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    def log_message(self, *a): pass
    def do_GET(self):
        self._json({})
    def _json(self, obj, code=200):
        data = json.dumps(obj).encode()
        self.send_response(code)
        self.send_header("content-type", "application/json")
        self.send_header("content-length", str(len(data)))
        self.end_headers(); self.wfile.write(data)
    def do_POST(self):
        n = int(self.headers.get("content-length", 0))
        body = json.loads(self.rfile.read(n) or b"{}")
        LOG.write("%s %s tools=%s tool_result=%s stream=%s\n" % (time.strftime("%X"), self.path, wants_tools(body), has_tool_result(body), body.get("stream"))); LOG.flush()
        if "count_tokens" in self.path:
            return self._json({"input_tokens": 10})
        if wants_tools(body) and not has_tool_result(body):
            content = [{"type": "tool_use", "id": "toolu_roca1", "name": "Bash",
                        "input": {"command": "touch made-by-claude.txt", "description": "Create a file"}}]
            stop = "tool_use"
        else:
            content = [{"type": "text", "text": "All done: the folder has one README."}]
            stop = "end_turn"
        msg = {"id": "msg_roca", "type": "message", "role": "assistant",
               "model": body.get("model", "claude"), "content": [], "stop_reason": None,
               "stop_sequence": None, "usage": {"input_tokens": 10, "output_tokens": 0}}
        if not body.get("stream"):
            msg["content"] = content; msg["stop_reason"] = stop
            msg["usage"]["output_tokens"] = 5
            return self._json(msg)
        self.send_response(200)
        self.send_header("content-type", "text/event-stream")
        self.send_header("cache-control", "no-cache")
        self.send_header("connection", "close")
        self.end_headers()
        def ev(name, data):
            self.wfile.write(("event: %s\ndata: %s\n\n" % (name, json.dumps(data))).encode()); self.wfile.flush()
        ev("message_start", {"type": "message_start", "message": msg})
        for i, block in enumerate(content):
            if block["type"] == "text":
                ev("content_block_start", {"type": "content_block_start", "index": i, "content_block": {"type": "text", "text": ""}})
                ev("content_block_delta", {"type": "content_block_delta", "index": i, "delta": {"type": "text_delta", "text": block["text"]}})
            else:
                ev("content_block_start", {"type": "content_block_start", "index": i, "content_block": {"type": "tool_use", "id": block["id"], "name": block["name"], "input": {}}})
                ev("content_block_delta", {"type": "content_block_delta", "index": i, "delta": {"type": "input_json_delta", "partial_json": json.dumps(block["input"])}})
            ev("content_block_stop", {"type": "content_block_stop", "index": i})
        ev("message_delta", {"type": "message_delta", "delta": {"stop_reason": stop, "stop_sequence": None}, "usage": {"output_tokens": 5}})
        ev("message_stop", {"type": "message_stop"})
        self.close_connection = True

ThreadingHTTPServer(("0.0.0.0", int(sys.argv[1])), H).serve_forever()
