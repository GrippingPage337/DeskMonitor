"""One local OAuth PKCE login. No client secret or background PC process."""
import base64
import hashlib
import json
import re
import secrets
import time
import webbrowser
from http.server import BaseHTTPRequestHandler, HTTPServer
from urllib.parse import parse_qs, urlencode, urlsplit
from urllib.request import urlopen

REDIRECT = 'http://127.0.0.1:8888/callback'


def challenge(verifier):
    digest = hashlib.sha256(verifier.encode('ascii')).digest()
    return base64.urlsafe_b64encode(digest).decode().rstrip('=')


def pair(client_id, destination):
    if not re.fullmatch('[a-zA-Z0-9]{32}', client_id):
        raise ValueError('Check your 32-character Spotify Client ID')
    verifier, state = secrets.token_urlsafe(48), secrets.token_urlsafe(24)
    auth = 'https://accounts.spotify.com/authorize?' + urlencode(dict(
        client_id=client_id, redirect_uri=REDIRECT, response_type='code',
        code_challenge_method='S256', code_challenge=challenge(verifier), state=state,
        scope='user-read-playback-state user-modify-playback-state'))

    class Callback(BaseHTTPRequestHandler):
        def log_message(self, *args):
            pass

        def do_GET(self):
            uri = urlsplit(self.path)
            query = parse_qs(uri.query)
            if (self.headers.get('Host') != '127.0.0.1:8888' or uri.path != '/callback'
                    or query.get('state') != [state]):
                self.send_error(400)
                return
            self.server.code = query.get('code', [''])[0]
            self.send_response(200)
            self.send_header('Content-Type', 'text/plain')
            self.send_header('Cache-Control', 'no-store')
            self.end_headers()
            self.wfile.write(b'Return to the DeskMonitor setup window.')

    with HTTPServer(('127.0.0.1', 8888), Callback) as server:
        server.timeout = 1
        deadline = time.monotonic()+240
        print('Approve Spotify in your browser on this PC.')
        if not webbrowser.open(auth):
            print(auth)
        while not hasattr(server, 'code') and time.monotonic() < deadline:
            server.handle_request()
        if not getattr(server, 'code', ''):
            raise RuntimeError('Sign-in cancelled or timed out')
    form = urlencode(dict(client_id=client_id, code=server.code, redirect_uri=REDIRECT,
                          grant_type='authorization_code', code_verifier=verifier))
    with urlopen('https://accounts.spotify.com/api/token', form.encode(), timeout=20) as res:
        token = json.load(res)['refresh_token']
    if not token:
        raise RuntimeError('No refresh token returned')
    destination.write_text('#pragma once\n#define SPOTIFY_CLIENT '+json.dumps(client_id)
                           +'\n#define SPOTIFY_KEY "s'+secrets.token_hex(6)+'"\n'
                           +'#define SPOTIFY_REFRESH '+json.dumps(token)+'\n', encoding='utf8')
