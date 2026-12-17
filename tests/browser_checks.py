"""Optional local browser smoke test. Requires Playwright and Microsoft Edge."""
from playwright.sync_api import sync_playwright, expect
from pathlib import Path
import sys

url = sys.argv[1] if len(sys.argv)>1 else 'http://127.0.0.1:8820/'
with sync_playwright() as w:
    browser = w.chromium.launch(channel='msedge')
    for width in (1440,390):
        page=browser.new_page(viewport={'width':width,'height':900})
        errors=[]
        page.on('pageerror', lambda e:errors.append(str(e)))
        page.goto(url)
        def click(label):
            page.get_by_role('button',name=label,exact=True).click()
        def text(s):
            expect(page.get_by_text(s,exact=False).filter(visible=True).first).to_be_visible(timeout=10000)
        text('服务在线')
        text('HF104')
        expect(page.locator('nav [aria-current="page"]')).to_have_text('航线规划')
        assert page.locator('.art img').evaluate('(img) => img.complete && img.naturalWidth > 0')
        page.get_by_title('播放模拟').click()
        text('飞行中')
        page.get_by_title('暂停').click()
        page.get_by_title('从头开始').click()
        page.locator('aside select').first.select_option('via')
        click('查询航线')
        text('HF102')
        click('合肥 → 洛杉矶')
        text('ICNLAX')
        if width == 390:
            page.set_viewport_size({'width':320,'height':800})
            assert page.evaluate('document.body.scrollWidth <= innerWidth')
            page.set_viewport_size({'width':width,'height':900})
        if len(sys.argv)>2:
            page.screenshot(path=str(Path(sys.argv[2])/f'ocean{width}.png'),full_page=True)
        page.locator('aside select').last.select_option('120')
        click('查询航线')
        text('ARNORD')
        click('旧金山 → 檀香山')
        text('SFOHNL')
        page.locator('aside select').last.select_option('120')
        click('查询航线')
        text('没有匹配的路线')
        click('恢复合肥示例')
        text('HF104')
        click('机场目录')
        text('ZSOF')
        page.get_by_label('查询内容').fill('SFO')
        click('查询')
        text('KSFO')
        click('航班查询')
        click('回放合肥离线快照')
        text('合肥历史回放')
        text('19 条观测')
        page.get_by_label('查询类型').select_option('simulation')
        click('查询')
        text('模拟飞行中')
        assert not errors,errors
        assert page.evaluate('document.body.scrollWidth <= innerWidth')
        print(width,'OK')
        page.close()
    browser.close()
