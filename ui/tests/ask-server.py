# A stand-in for Anthropic's Messages API for Ask's panel test (ui/tests/run.sh): answers each POST with the next
# canned reply and writes what it was sent, one request per file, into the folder given.
#   python3 -I ask-server.py <port file> <requests folder>
import http.server
import json
import os
import sys

PORT_FILE, OUT = sys.argv[1], sys.argv[2]
REPLIES = [
    {"content": [{"type": "text", "text": "Head **north** out of the village and cross the bridge.\n\n- The cave is past the second tree."}],
     "stop_reason": "end_turn"},
    {"content": [{"type": "text", "text": "Talk to the old man by the well first: he gives you the lamp."}],
     "stop_reason": "end_turn"},
]
seen = 0


class Handler(http.server.BaseHTTPRequestHandler):
    def do_POST(self):
        global seen
        body = self.rfile.read(int(self.headers.get("Content-Length", 0)))
        with open(os.path.join(OUT, "request-%d.json" % seen), "wb") as f:
            f.write(body)
        with open(os.path.join(OUT, "headers-%d.txt" % seen), "w") as f:
            f.write(str(self.headers))
        reply = json.dumps(REPLIES[min(seen, len(REPLIES) - 1)]).encode()
        seen += 1
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(reply)))
        self.end_headers()
        self.wfile.write(reply)

    def log_message(self, *args):
        pass


server = http.server.HTTPServer(("127.0.0.1", 0), Handler)
with open(PORT_FILE, "w") as f:
    f.write(str(server.server_address[1]))
server.serve_forever()
