from http.server import SimpleHTTPRequestHandler,ThreadingHTTPServer
from pathlib import Path
import webbrowser,os
os.chdir(Path(__file__).resolve().parent)
class Preview(SimpleHTTPRequestHandler):
    def send_head(self):
        if self.path not in ('/', '/index.html','/Dewdrop.mp4'):
            self.send_error(404)
            return
        return super().send_head()
if __name__=='__main__':
    with ThreadingHTTPServer(('127.0.0.1',0),Preview) as http:
        url='http://127.0.0.1:%d/' % http.server_port
        print('Close this window to stop the preview.',url)
        webbrowser.open(url)
        http.serve_forever()
