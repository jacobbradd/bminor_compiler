Simple wrapper around flex.

Input: file pointer to input and string to hold the output filename, verbose boolean
Output: string of lexed tokens, output to temporary file, and stdout if verbose

Creates a temporary file, then lexes the file according to `/notes/b_minor_tokens.flex`

Output is written in the form
`[token type] [length of token data] [token data]`
Token data is limited to `999999` characters. The verbose output shows helpful identifiers for the token type.

Example: `x: int;` translates to the three tokens
```
037 0000001 x
044 0000001 :
007 0000003 int
```

## Supported tokens:
See `notes/b_minor_tokens.flex` for the actual description.
#### Keywords
`array bool char else false for function if int print return stirng true void while`

#### Data types
integer literals `123`, string literals `"string"`, character literals  `'c'`, identifiers `x`.

Integers are defined as either `0` or a nonzero digit followed by digits, with underscores allowed in order to separate digits. Note that operators like `+` and `-` are treated separately.

Characters and strings: does not allow newlines but allows escaped sequences `\b, \t, \n, \f, \r, \", \', \\, \[octal]`

Identifiers: a "letter" is `[a-zA-Z]` or underscore, and an identifier starts with a letter followed by letters or digits.

#### Operators
`( ) { } [ ] ; , : + - (  & ^ |  ~ && || ! % < <= > >= ++ -- = == !=`
#### Comments
Supports both `/* traditional comments */` and `//end of line comments`
