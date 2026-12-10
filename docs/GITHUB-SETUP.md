# Putting ImageKey on GitHub, and sending ML-DSA to Pico FIDO

ImageKey version 0.0.7

This guide starts from nothing: a GitHub account (MindFarter) and an Ubuntu
computer. Do the parts in order. Every command is typed in a terminal.

* Part 1: set up git and the GitHub command (once)
* Part 2: put ImageKey on GitHub as MindFarter/ImageKey
* Part 3: fork Pico FIDO and pico-keys-sdk, and send the ML-DSA pull requests
* Part 4: putting out a new ImageKey version later
* Part 5: working with Copilot

Words used here:

* Repository (repo): a project's folder on GitHub, with its full history.
* Commit: one saved change, with a message saying what it is.
* Fork: your own copy of someone else's repository on GitHub.
* Branch: a separate line of work inside a repository.
* Pull request: asking the owner of a repository to take a branch from your fork.
* Release: a numbered version on GitHub, with files such as a zip attached.


## Part 1: set up git and the GitHub command (once)

### 1.1 Install

    sudo apt install git gh

gh is GitHub's own command. It signs in for you and can create repositories,
forks, releases and pull requests without the website.

### 1.2 Keep your email address private

On GitHub, open your picture (top right), then Settings, then Emails.

1. Tick "Keep my email addresses private".
2. Tick "Block command line pushes that expose my email".
3. Under the first tick box GitHub shows an address ending in
   @users.noreply.github.com, starting with a number and +MindFarter. Copy it.

Every commit carries a name and an email, and anyone can read them. This address
stands in for your real one.

### 1.3 Tell git who you are

Paste the address from 1.2 in place of the example:

    git config --global user.name "MindFarter"
    git config --global user.email "12345678+MindFarter@users.noreply.github.com"
    git config --global init.defaultBranch main

### 1.4 Sign gh in to GitHub

    gh auth login

Answer:

* Where do you use GitHub? GitHub.com
* Preferred protocol? HTTPS
* Authenticate Git with your GitHub credentials? Yes
* How would you like to authenticate? Login with a web browser

gh shows a one-time code and opens the browser. Enter the code there and allow
access. Check it worked:

    gh auth status

It should say you are logged in as MindFarter.


## Part 2: put ImageKey on GitHub

### 2.1 Unpack this version into your workspace

    mkdir -p ~/workspace
    cd ~/workspace
    unzip ~/Downloads/ImageKeyv0.0.7.zip

You now have ~/workspace/ImageKey. (Change ~/Downloads if the zip is somewhere
else.)

### 2.2 Make it a git repository with one first commit

    cd ~/workspace/ImageKey
    git init
    git add .
    git commit -m "ImageKey 0.0.7"

The .gitignore file in ImageKey keeps build folders, zips and signing keys out
of git, so "git add ." is safe here.

### 2.3 Create the repository on GitHub and upload

    gh repo create MindFarter/ImageKey --public --source=. --remote=origin --push --description "Open-source USB passkey with a screen: shows each site's picture before you sign in. Built on Pico FIDO."

This makes https://github.com/MindFarter/ImageKey and uploads everything.
GitHub reads the LICENSE file by itself and shows "AGPL-3.0 license" on the
repository's page.

Add topics, so people searching GitHub can find it:

    gh repo edit MindFarter/ImageKey --add-topic fido2 --add-topic passkeys --add-topic security-key --add-topic esp32-s3 --add-topic pico-fido --add-topic lcd-wizard --add-topic accessibility --add-topic post-quantum

### 2.4 Make the 0.0.7 release

    git tag v0.0.7
    git push origin v0.0.7
    gh release create v0.0.7 ~/Downloads/ImageKeyv0.0.7.zip --title "ImageKey 0.0.7" --notes "See CHANGELOG.md for what is in this version."

The release page, https://github.com/MindFarter/ImageKey/releases, is where
people download it. The READMEs already point there.

### 2.5 Check

Open https://github.com/MindFarter/ImageKey. You should see the README, the
licence, the topics, and the release on the right.


## Part 3: send the ML-DSA change to Pico FIDO

There are two pull requests: one to Pico FIDO, one to pico-keys-sdk (Pico FIDO's
toolkit). Both are Pol Henarejos's repositories. The commits are ready in
ImageKey's upstream folder.

Use separate folders for this (pico-fido-pr and pico-keys-sdk-pr), so your
ImageKey build folder (~/workspace/pico-fido) stays as it is.

### 3.1 Optional: ask first

Some maintainers like to hear about a bigger change before it arrives. To ask:

    gh issue create --repo polhenarejos/pico-fido --title "ML-DSA-44/65 passkeys: would you like a pull request?" --body-file ~/workspace/ImageKey/upstream/pico-fido-PR-description.md

Then wait for a reply before going on. Skipping this is fine too.

### 3.2 Fork Pico FIDO and add the commit

    cd ~/workspace
    gh repo fork polhenarejos/pico-fido --clone -- pico-fido-pr
    cd pico-fido-pr
    git submodule update --init --recursive
    git checkout -b mldsa-passkeys
    git am -3 ../ImageKey/upstream/pico-fido-0001-Add-ML-DSA-44-and-ML-DSA-65-passkeys.patch
    git commit --amend --reset-author --no-edit

What these do:

* gh repo fork makes github.com/MindFarter/pico-fido and downloads it into the
  folder pico-fido-pr.
* git checkout -b makes the branch mldsa-passkeys for the change.
* git am adds the ready-made commit, with its title and message.
* git commit --amend --reset-author puts your name and private email (Part 1) on
  the commit, in place of the "Your Name" placeholder.

The patch was made against Pico FIDO commit
b97372c307cecc9136927cdd7cae133ee8702908. If Pico FIDO has changed since,
"git am -3" merges the change in. If it stops and says there is a conflict, run
"git am --abort" (that undoes it) and ask for help; never send it half-applied.

### 3.3 Upload the branch and open the pull request

    git push -u origin mldsa-passkeys
    gh pr create --repo polhenarejos/pico-fido --base main --head MindFarter:mldsa-passkeys --title "Add ML-DSA-44 and ML-DSA-65 passkeys (COSE -48, -49)" --body-file ../ImageKey/upstream/pico-fido-PR-description.md

gh prints the pull request's address. Keep it: the pico-keys-sdk pull request
mentions it.

### 3.4 The same for pico-keys-sdk

    cd ~/workspace
    gh repo fork polhenarejos/pico-keys-sdk --clone -- pico-keys-sdk-pr
    cd pico-keys-sdk-pr
    git checkout -b mldsa-room
    git am -3 ../ImageKey/upstream/pico-keys-sdk-0001-Make-room-for-ML-DSA.patch
    git commit --amend --reset-author --no-edit
    git push -u origin mldsa-room
    gh pr create --repo polhenarejos/pico-keys-sdk --base main --head MindFarter:mldsa-room --title "Make room for ML-DSA (ENABLE_PQC) in the USB buffer and ESP32 task stacks" --body-file ../ImageKey/upstream/pico-keys-sdk-PR-description.md

gh prints this pull request's address too. Link the two by commenting on it,
putting the pico-keys-sdk address first and the pico-fido address (from 3.3) at
the end:

    gh pr comment PICO-KEYS-SDK-PR-ADDRESS --body "Companion to the Pico FIDO pull request: PICO-FIDO-PR-ADDRESS"

For example, the addresses look like
https://github.com/polhenarejos/pico-keys-sdk/pull/12.

### 3.5 After sending

* GitHub emails you when Pol replies. Answer on the pull request's page.
* If he asks for changes: make them in pico-fido-pr (or pico-keys-sdk-pr), then

      git add -A
      git commit -m "Say what changed"
      git push

  The pull request updates itself.
* If he merges it, a later ImageKey version can drop
  patches/pico-fido-mldsa.patch and use Pico FIDO as it is.


## Part 4: a new ImageKey version later

When a new ImageKey zip arrives (for example ImageKeyv0.0.8.zip):

    cd ~/workspace
    rm -rf /tmp/imagekey-new
    mkdir /tmp/imagekey-new
    unzip -q ~/Downloads/ImageKeyv0.0.8.zip -d /tmp/imagekey-new
    rsync -a --delete --exclude .git /tmp/imagekey-new/ImageKey/ ~/workspace/ImageKey/
    cd ~/workspace/ImageKey
    git status
    git add -A
    git commit -m "ImageKey 0.0.8"
    git push
    git tag v0.0.8
    git push origin v0.0.8
    gh release create v0.0.8 ~/Downloads/ImageKeyv0.0.8.zip --title "ImageKey 0.0.8" --notes "See CHANGELOG.md for what is in this version."

The rsync line makes your folder exactly match the new version (files that were
removed are removed too) but keeps git's own .git folder. "git status" lists
what changed, so you can look before committing.


## Part 5: working with Copilot

Copilot can run these steps with you. Things that help:

* Give it this file and say which part and step you are on.
* If a command prints an error, paste the whole error to Copilot.
* Never paste a password, a GitHub token or the code from "gh auth login" into
  any chat. gh keeps your sign-in itself.
* Never commit a signing key (*.pem). ImageKey's .gitignore blocks them, but
  keep the ESP32 secure-boot key out of the ImageKey folder anyway.
