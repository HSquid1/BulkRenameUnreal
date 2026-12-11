# BulkRename

This is a plugin to quickly sort your misnamed files and files in the wrong folders.

## Features

- Lists and selects all files that are misnamed or missorted.
- Renames and sorts them properly.
- Fully configurable to fit your naming rules

## Requirements

- Unreal Engine 5.X
- Supported platforms: Windows / Linux / Mac
- A C++ project (the plugin must be compiled from source)

## Installation

1. Copy the `BulkRenamer` folder into your project's `Plugins/` directory:
   ```
   YourProject/
   └── Plugins/
       └── BulkRenamer/
   ```
2. Right-click your `.uproject` file and select **Generate Visual Studio project files** (or the equivalent for your IDE).
3. Open the project and build it.
4. In the editor, go to **Edit > Plugins**, search for "BulkRenamer", and make sure it is enabled.
5. Restart the editor if prompted.

## Usage

1. Open the plugin window from **Window > Bulk Rename**.
2. The project will automatically create a config Data Asset at "`Game/BulkRenamerPlugin/DA_ToolConfig`". You can open it manually or through the "Open Config" button in the window. This asset must not be moved or renamed.
3. Use the Refresh button to check the naming of all assets in the project.
4. (Optional) Click on the asset to open it in the content browser and rename it manually (then use Refresh if you do)
5. Click on the Bulk Rename button to rename all assets.

## Configuration

| Setting                  | Type   | Description                                                                                            |
|--------------------------|--------|--------------------------------------------------------------------------------------------------------|
| `Use Hyphen as splitter` | bool   | What the plugin will use separate the name of the object from prefix / suffix. True : `-`, false : `_` |
| `Target Class`           | class  | What class are these rules for ?                                                                       |
| `Prefix`                 | string | What prefix to apply to assets of that class on (leave blank for none)                                 |
| `Suffix`                 | string | What suffix to apply to assets of that class on (leave blank for none)                                 |
| `File Path`              | string | Where to put assets of that class in (leave blank to leave them where they are)                        |

## Known Issues

- Sometimes logs errors because of a modified collection. These errors are silent and do nothing

## License

This project is not licensed yet. See the [LICENSE](LICENSE) file for details (when it will exist).

## Contact

Your Name – your.email@example.com