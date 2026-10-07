# How to use formatting

1. install clang-format
2. make some changes and watch it with `git add`
3. run `.git/hooks/pre-comit`

- if there is some error, you will have to navigate to .git/hooks/pre-comit and change the path to clang-format

# Please add the executable of every file you create to .gitignore

- e.g. "src/main"
- it will keep the git repository clean
