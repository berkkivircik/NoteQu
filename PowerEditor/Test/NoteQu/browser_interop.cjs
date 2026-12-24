// Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
// Optional Windows test. Requires Playwright and Edge. Uses a disposable context
// and the system clipboard. No external page or existing profile is opened.
const { chromium } = require('playwright');
const { spawnSync } = require('node:child_process');
const { join } = require('node:path');
const assert = require('node:assert/strict');
(async () => {
    const browser = await chromium.launch({channel:'msedge', headless:false});
    try {
        const page = await browser.newPage();
        await page.setContent('<div id="source" contenteditable="true"><b style="color:#1976ad;font-size:24px"><i>NoteQu sample</i></b></div><div id="target" contenteditable="true"></div>');
        await page.locator('#source').focus();
        await page.keyboard.press('Control+a');
        await page.keyboard.press('Control+c');
        const result = spawnSync('python',[join(__dirname, 'clipboard_interop.py'),process.argv[2]],{stdio:'inherit',timeout:40000});
        assert.equal(result.status,0);
        await page.bringToFront();
        const output = page.locator('#target');
        await output.focus();
        await page.keyboard.press('Control+v');
        await page.waitForFunction(() => document.querySelector('#target').textContent.includes('NoteQu sample'),null,{timeout:5000});
        const format = await output.evaluate(target => {
            const leaf = document.createTreeWalker(target,NodeFilter.SHOW_TEXT).nextNode();
            const style = getComputedStyle(leaf.parentElement);
            return [style.color,style.fontSize,style.fontWeight,style.fontStyle];
        });
        assert.deepEqual(format, ['rgb(25, 118, 173)','24px','700','italic']);
        console.log('PASS Edge to NoteQu to Edge including text, color, size, bold and italic');
    } finally { await browser.close(); }
})().catch(error => {console.error(error);process.exitCode=1;});
