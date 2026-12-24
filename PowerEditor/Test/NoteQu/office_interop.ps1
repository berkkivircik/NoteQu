# Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
# Optional live test. Requires locally installed desktop Office and uses the system clipboard.
param([Parameter(Mandatory)][string]$Binary, [ValidateSet('Word','Excel')][string]$Source)
$ErrorActionPreference = 'Stop'
$application = $null
$book = $null
$target = $null
try {
    $image = if ($Source -eq 'Word') { 'WINWORD' } else { 'EXCEL' }
    if (Get-Process -Name $image -ErrorAction SilentlyContinue) { throw 'A user Office instance is active. Skipping live test.' }
    $application = New-Object -ComObject "$Source.Application"
    $application.Visible = $false
    $application.DisplayAlerts = 0
    if ($Source -eq 'Word') {
        $book = $application.Documents.Add()
        $range = $book.Range(0,0)
        $range.Text = 'NoteQu sample'
        $range = $book.Range(0,13)
        $range.Font.Bold = -1
        $range.Font.Italic = -1
        $range.Font.Size = 18
        $range.Font.Color = 255
        $range.Copy()
    } else {
        $book = $application.Workbooks.Add()
        $sheet = $book.Worksheets.Item(1)
        $sheet.Cells.Item(1,1).Value2 = 'NoteQu'
        $sheet.Cells.Item(1,2).Value2 = 'sample'
        $range = $sheet.Range('A1:B1')
        $range.Font.Bold = $true
        $range.Font.Italic = $true
        $range.Font.Color = 255
        $range.Copy() | Out-Null
    }
    python -u "$PSScriptRoot/clipboard_interop.py" $Binary
    if ($LASTEXITCODE) {throw "$Source import failed"}
    if ($Source -eq 'Excel') {
        $target = $application.Workbooks.Add()
        $out = $target.Worksheets.Item(1)
        $out.Paste($out.Range('A1')) | Out-Null
        if ($out.Cells.Item(1,1).Value2 -ne 'NoteQu' -or $out.Cells.Item(1,2).Value2 -ne 'sample' -or
            !$out.Cells.Item(1,1).Font.Bold) {throw 'Excel cell round trip failed'}
        'PASS Excel to NoteQu to Excel including bold and two cells'
        return
    }
    $target = $application.Documents.Add()
    $target.Range(0,0).Paste()
    $actual = $target.Content.Text.Trim()
    $first = $target.Range(0,1)
    if ($actual -ne 'NoteQu sample' -or !$first.Font.Bold -or !$first.Font.Italic -or
        $first.Font.Size -ne 18 -or $first.Font.Color -ne 255) {throw 'Word formatting round trip failed'}
    'PASS Word to NoteQu to Word including size, bold, italic and red text'
} finally {
    if ($target) {$target.Close(0)}
    if ($book) {$book.Close(0)}
    if ($application) {$application.Quit()}
}
