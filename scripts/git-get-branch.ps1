$HASH = git log --pretty=%h -1 2>$null
if ($HASH) {
    git show-ref 2>$null | select-string $HASH | select-string -NotMatch HEAD | foreach {$_ -replace '.*/(.*)','$1'}
} else {
    Write-Output "main"
}
