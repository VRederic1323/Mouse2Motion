param([ValidateSet('Status','Commit','Tag')][string]$Action='Status',[string]$Name)
$ErrorActionPreference='Stop'
Push-Location (Split-Path $PSScriptRoot)
try {
    if(!(Test-Path .git)){throw 'Kein lokales Repository'}
    switch($Action){
        'Status' {git status --short --branch; git log -1 --oneline}
        'Commit' {
            if(!$Name){throw 'Commit-Nachricht fehlt'}
            git add -- AGENTS.md Docs Scripts Recovery .gitignore .gitattributes
            if($LASTEXITCODE){throw 'git add'}
            git commit -m $Name -- AGENTS.md Docs Scripts Recovery .gitignore .gitattributes
        }
        'Tag' {
            if($Name -notmatch '^v[\w.-]+$'){throw 'Beispiel v2.0-recovery.1'}
            if(git status --porcelain){throw 'Arbeitskopie nicht sauber'}
            git tag -a $Name -m $Name
        }
    }
    if($LASTEXITCODE){throw 'Git fehlgeschlagen'}
}finally{Pop-Location}
