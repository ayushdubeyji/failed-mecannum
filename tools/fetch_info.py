import requests
import re

headers = {'User-Agent': 'Mozilla/5.0 (Windows NT 10.0; Win64; x64)'}

redirect_urls = {
    'vl53l0x': 'https://vertexaisearch.cloud.google.com/grounding-api-redirect/AUZIYQEoV7RocasxzogfN8fOsV_qa0eAXYOgRtZqoZNNekAHa5O72YoYYUbPHs2x8YXaB0ybCFuXbuTqbMgXBcxrHUvNn5eRy1fX59D83DzHQrWNxsYzDuWFapJcnwjtgRXMkOMHZgxwLrNs82uTohCr0XhjY2bPLu4X3w8IAEi5Vd9fJEOh',
    'xl4015_handsontec': 'https://vertexaisearch.cloud.google.com/grounding-api-redirect/AUZIYQGrzAzP4ElYfJF8DQTP69JSzhfs_o279f_fsU4LdJrUePIBilKuxKpWKjXRc5O6l5tzrq5BDsIKqH_l6_r6ia3jfqFfVmSZpEveU9M57X2-rvvOoUbau_4N0AXxyMnPAqeRJjFq7sRc7UzzAjjK7ck7Ah1rvgfdlLYk8IVpHnz7xB54Cq01IY-cWOqm_6vgAX2FZEYULzgDTViK1kZxhg==',
    'mpu6050': 'https://vertexaisearch.cloud.google.com/grounding-api-redirect/AUZIYQE9IoGNVZpBVOcrggNBHJUS03n5j3qc1wfcsJqdMS2jz12hcqMLW4ne2xorDtvBfrlkMzA7NXRU3iRS9tzcTV9FbIhsqkHSlMX0f-LPa71XEilP-CENmznrA1VIMqaUR9cpDLBzTzl8asUWnlqcREhmq7H3AVhSKqB3F3cA29ZguzlNZwfiDg8Tvdgy',
    'mecanum_wheels': 'https://vertexaisearch.cloud.google.com/grounding-api-redirect/AUZIYQEymS5kMRXEH3-Ytq6Jc5xgKcqYCFWrANH8ogE048rJARDA78Ul1pLnUzsTFdkqnrkEmuCaelI-oYmGxns4pKMlF2e5BPipaZf30y4xHUmCd8vd6Qhrn_48xwFkv9ae0alUVcAg_LXpdHgdXcILB5UXjsYzgZ6VecgxY7C8gkBOERWxcjc78ZBrrRnRASMQ'
}

for name, url in redirect_urls.items():
    try:
        r = requests.get(url, headers=headers, timeout=10)
        print(f"[{name}] -> {r.url}")
        m_title = re.search(r'<h1[^>]*>(.*?)</h1>', r.text, re.DOTALL | re.IGNORECASE)
        m_price = re.search(r'<h2[^>]*>(.*?)</h2>', r.text, re.DOTALL | re.IGNORECASE)
        if m_title:
            print("  Title:", re.sub(r'<[^>]+>', '', m_title.group(1)).strip())
        if m_price:
            print("  Price:", re.sub(r'<[^>]+>', '', m_price.group(1)).strip())
    except Exception as e:
        print(f"[{name}] error: {e}")
