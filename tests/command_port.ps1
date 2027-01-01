# Essais du port de commande du Studio (127.0.0.1:33195). Le Studio doit tourner ; il est fermé à la fin.
# Écrit une ligne « PASS: … » ou « FAIL: … » par contrôle. Appelé par bbfx-tests.ps1.
$latin = [Text.Encoding]::GetEncoding(28591)

function Open-Link($address = "127.0.0.1") {
    $client = New-Object Net.Sockets.TcpClient
    $wait = $client.BeginConnect($address, 33195, $null, $null)
    if (-not $wait.AsyncWaitHandle.WaitOne(2000)) { $client.Close(); throw "délai" }
    $client.EndConnect($wait)
    return $client
}
function Send($client, $text) { $bytes = $latin.GetBytes($text); $client.GetStream().Write($bytes, 0, $bytes.Length) }

# Lit jusqu'à une fin de ligne, la fermeture ou le délai, large pour un PC chargé : une réponse en retard décalerait les suivantes.
function Receive($client, $milliseconds = 20000, $stream = $null) {
    if (-not $stream) {
        if (-not $client.Connected) { return @{ Text = ""; Closed = $true } }
        $stream = $client.GetStream()
    }
    $stream.ReadTimeout = $milliseconds
    $buffer = New-Object byte[] 65536
    $text = New-Object Text.StringBuilder
    try {
        while ($true) {
            $count = $stream.Read($buffer, 0, $buffer.Length)
            if ($count -eq 0) { return @{ Text = "$text"; Closed = $true } }
            [void]$text.Append($latin.GetString($buffer, 0, $count))
            if ($buffer[$count - 1] -eq 10) { return @{ Text = "$text"; Closed = $false } }
        }
    }
    catch {
        $socket = $_.Exception.GetBaseException() -as [Net.Sockets.SocketException]
        return @{ Text = "$text"; Closed = ($null -ne $socket -and $socket.SocketErrorCode -ne "TimedOut") }
    }
}
function Test-Closed($client) {
    for ($i = 0; $i -lt 60; $i++) { if ((Receive $client 300).Closed) { return $true } }
    return $false
}
function Check($name, $ok, $detail) { if ($ok) { "PASS: $name" } else { "FAIL: $name — $detail" } }

$first = Open-Link
# Le port s'ouvre avant la préparation du premier démarrage, plus longue quand d'autres essais tournent : la première réponse l'attend.
Send $first "1+1`n"; $answer = (Receive $first 180000).Text.Trim()
Check "POR-001 connexion locale acceptée" ($answer -eq "--> 2") $answer
# Lancé avec un lien bbfx:// : sa question se voit, la galerie ne la couvre pas.
Start-Sleep -Seconds 2
Send $first "tostring(dbg.popup_open()) .. ' ' .. tostring(dbg.gallery_state().shown)`n"; $answer = (Receive $first).Text.Trim()
Check "POR-010 la question d'un lien est devant" ($answer -eq "--> true false") $answer

$accepted = @()
$addresses = @([Net.Dns]::GetHostAddresses([Net.Dns]::GetHostName()) | Where-Object { $_.AddressFamily -eq "InterNetwork" -and -not [Net.IPAddress]::IsLoopback($_) })
foreach ($address in $addresses) { try { (Open-Link $address.ToString()).Close(); $accepted += $address } catch { } }
Check "POR-002 connexion par l'adresse réseau refusée ($($addresses.Count) essayées)" ($accepted.Count -eq 0) "acceptée"

$requests = [ordered]@{
    "POST"     = "POST / HTTP/1.1`r`nHost: localhost:33195`r`nContent-Length: 30`r`n`r`n_piege=1`n_piege=1`n"
    "GET"      = "GET /_piege=1 HTTP/1.1`r`n`r`n_piege=1`n"
    "chiffrée" = "$([char]0x16)$([char]3)$([char]1)$([char]2)$([char]0)`n_piege=1`n"
}
foreach ($name in $requests.Keys) {
    $web = Open-Link; Send $web $requests[$name]; $closed = Test-Closed $web; $web.Close()
    Start-Sleep -Milliseconds 300
    Send $first "tostring(_piege)`n"; $answer = (Receive $first).Text.Trim()
    Check "POR-003 requête web $name fermée sans rien exécuter" ($closed -and $answer -eq "--> nil") "fermée=$closed $answer"
}

$second = Open-Link
Send $second "2+2`n"; $answer = (Receive $second).Text.Trim()
Check "POR-004 deuxième client accepté" ($answer -eq "--> 4") $answer
$third = Open-Link; $refusal = Receive $third
Check "POR-005 troisième client refusé avec un message" ($refusal.Text -match "too many clients" -and ($refusal.Closed -or (Test-Closed $third))) $refusal.Text
$third.Close()
Send $first "3+3`n"; $answer = (Receive $first).Text.Trim()
Check "POR-006 le premier client n'est pas gêné" ($answer -eq "--> 6") $answer
try { Send $second ("return " + "1" * 70000) } catch { }
$refusal = Receive $second
Check "POR-007 ligne de plus de 64 Kio refusée" ($refusal.Text -match "longer than 64 KiB" -and ($refusal.Closed -or (Test-Closed $second))) $refusal.Text
$second.Close(); Start-Sleep -Milliseconds 300
Send $first ("#('" + "x" * 60000 + "')`n"); $answer = (Receive $first).Text.Trim()
Check "POR-008 ligne de 60 Kio acceptée" ($answer -eq "--> 60000") $answer
Send $first "('y'):rep(900000)`n"; $answer = Receive $first
Check "POR-009 longue réponse reçue en entier" ($answer.Text.Length -eq 900005) $answer.Text.Length
# .NET dit « déconnecté » dès que ce client a fini d'écrire : son flux se prend avant.
$half = Open-Link; $stream = $half.GetStream(); Send $half "5+5`n"; $half.Client.Shutdown([Net.Sockets.SocketShutdown]::Send)
$answer = (Receive $half 20000 $stream).Text.Trim(); $half.Close()
Check "POR-011 un client qui a fini d'écrire lit encore sa réponse" ($answer -eq "--> 10") $answer
Start-Sleep -Milliseconds 300
$flood = Open-Link; $blank = $latin.GetBytes((New-Object string ([char]10), 33554432))
[void]$flood.GetStream().BeginWrite($blank, 0, $blank.Length, $null, $null)
$pouring = [Diagnostics.Stopwatch]::StartNew()
Send $first "6+6`n"; $answer = (Receive $first).Text.Trim()
Check "POR-012 un client qui n'arrête pas d'écrire ne retient pas les autres" ($answer -eq "--> 12" -and $pouring.Elapsed.TotalSeconds -lt 2) "$answer en $($pouring.Elapsed.TotalSeconds) s"
$flood.Close()
Send $first "dbg.quit(0)`n"
