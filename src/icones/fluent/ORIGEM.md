# Fluent UI System Icons (pacote embutido)

- Projeto: https://github.com/microsoft/fluentui-system-icons
- Versão: 1.1.343 (a mesma que o mod baixa como pacote "Fluent")
- Arquivos: `https://cdn.jsdelivr.net/npm/@fluentui/svg-icons@1.1.343/icons/<nome>_24_regular.svg`, sem alteração
- Licença: MIT, em `LICENSE` (de `https://raw.githubusercontent.com/microsoft/fluentui-system-icons/1.1.343/LICENSE`)
- Baixados em 2026-11-28.

Só entram os 183 arquivos que a tabela `catalogo/icones.json` pede (campo `embedded`). Para refazer ou completar depois de mudar a tabela:

```
python3 catalogo/extrair_icones.py --vendor
```
