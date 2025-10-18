import qrcode
import uuid

n = 128

for i in range(n):
    id = uuid.uuid4()
    qr = qrcode.make(f"KosenFesPoll{id}")
    qr.save(f"qr/qr{id}.png", "png")
