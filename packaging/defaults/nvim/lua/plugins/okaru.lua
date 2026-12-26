--[es] OKARU: tema de la paleta activa, bordes cuadrados, animaciones suaves y el 郁 en la portada.
--[en] OKARU: active palette theme, square borders, smooth animations and 郁 on the start screen.
local border = "single"

return {
  {
    "LazyVim/LazyVim",
    opts = {
      colorscheme = function()
        if not pcall(vim.cmd.colorscheme, "okaru") then
          vim.cmd.colorscheme("habamax")
        end
      end,
    },
  },

  {
    "folke/snacks.nvim",
    opts = {
      dashboard = {
        preset = {
          header = [[
       ▄██▄                     
       ███          ███████████▄
 ██████████████████ ███▀▀▀▀▀███▀
 ▀▀▀▀████▀▀▀▀▀▀▀▀▀▀ ███    ███▀ 
    ▄███            ███   ▄███  
   ▄█████████████   ███  ▄███   
  █████▀▀▀▀▀▀▀███   ███  ███    
▄██████▄      ███   ███  ▀██▄   
 ▀█ █████████████   ███   ▀███  
    ███▀▀▀▀▀▀▀███   ███     ███ 
    ███▄▄▄▄▄▄▄███   ███     ████
    █████████████   ███     ████
    ███       ███   ███ ▄▄▄████ 
    ███       ███   ███ ▀███▀▀  
    ███   ▄▄▄████   ███         
    ███    ▀█▀▀▀    ███         

           O K A R U            ]],
        },
      },
      --[es] Curvas con salida suave, como las animaciones de la shell.
      --[en] Curves that ease out, like the shell's animations.
      animate = { easing = "outCubic", fps = 120 },
      scroll = { animate = { duration = { step = 10, total = 180 }, easing = "outCubic" } },
      indent = { animate = { easing = "outCubic", duration = { step = 15, total = 300 } } },
    },
  },

  { "folke/which-key.nvim", opts = { win = { border = border } } },
  { "mason-org/mason.nvim", opts = { ui = { border = border } } },
  { "folke/noice.nvim", opts = { presets = { lsp_doc_border = true } } },
  {
    "saghen/blink.cmp",
    opts = {
      completion = {
        menu = { border = border },
        documentation = { window = { border = border } },
      },
      signature = { window = { border = border } },
    },
  },

  --[es] Bash: los scripts de OKARU y del sistema (LazyVim no trae su servidor de serie).
  --[en] Bash: OKARU and system scripts (LazyVim does not ship its server by default).
  { "neovim/nvim-lspconfig", opts = { servers = { bashls = {} } } },
}
