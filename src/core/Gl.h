#pragma once

#include <OgreMatrix4.h>
#include <OgreTexture.h>
#include <OgreVector.h>
#include <SDL3/SDL_opengl.h>

#include <cstdint>
#include <map>
#include <string>

/// OpenGL 3.3 employé directement : passes d'écran, textures à plusieurs niveaux, simulations.
/// OGRE dessine les objets ; tout ce qui couvre l'image passe par ici, entre deux de ses rendus,
/// sous la protection de `KeptGlState`.
namespace bbfx::gl {

#define BBFX_GL_CALLS(X) \
    X(ACTIVETEXTURE, ActiveTexture) X(ATTACHSHADER, AttachShader) X(BINDBUFFER, BindBuffer) X(BINDBUFFERBASE, BindBufferBase) \
    X(BINDFRAMEBUFFER, BindFramebuffer) X(BINDSAMPLER, BindSampler) X(BINDVERTEXARRAY, BindVertexArray) X(BLITFRAMEBUFFER, BlitFramebuffer) \
    X(BLENDEQUATIONSEPARATE, BlendEquationSeparate) X(BLENDFUNCSEPARATE, BlendFuncSeparate) \
    X(BUFFERDATA, BufferData) X(CHECKFRAMEBUFFERSTATUS, CheckFramebufferStatus) \
    X(CLEARBUFFERFV, ClearBufferfv) X(COMPILESHADER, CompileShader) X(COMPRESSEDTEXIMAGE2D, CompressedTexImage2D) \
    X(CREATEPROGRAM, CreateProgram) X(CREATESHADER, CreateShader) X(DELETEBUFFERS, DeleteBuffers) \
    X(DELETEFRAMEBUFFERS, DeleteFramebuffers) X(DELETEPROGRAM, DeleteProgram) X(DELETEQUERIES, DeleteQueries) \
    X(DELETESHADER, DeleteShader) X(DELETEVERTEXARRAYS, DeleteVertexArrays) X(DRAWBUFFERS, DrawBuffers) \
    X(FRAMEBUFFERTEXTURE2D, FramebufferTexture2D) X(GENBUFFERS, GenBuffers) \
    X(GENERATEMIPMAP, GenerateMipmap) X(GENFRAMEBUFFERS, GenFramebuffers) X(GENQUERIES, GenQueries) \
    X(GENVERTEXARRAYS, GenVertexArrays) X(GETBUFFERSUBDATA, GetBufferSubData) X(GETPROGRAMINFOLOG, GetProgramInfoLog) X(GETPROGRAMIV, GetProgramiv) \
    X(GETQUERYOBJECTUI64V, GetQueryObjectui64v) X(GETQUERYOBJECTUIV, GetQueryObjectuiv) \
    X(GETSHADERINFOLOG, GetShaderInfoLog) X(GETSHADERIV, GetShaderiv) X(GETUNIFORMBLOCKINDEX, GetUniformBlockIndex) \
    X(GETUNIFORMLOCATION, GetUniformLocation) \
    X(LINKPROGRAM, LinkProgram) X(QUERYCOUNTER, QueryCounter) X(SHADERSOURCE, ShaderSource) \
    X(TEXIMAGE3D, TexImage3D) X(UNIFORM1F, Uniform1f) X(UNIFORM1I, Uniform1i) X(UNIFORM2F, Uniform2f) \
    X(UNIFORM3F, Uniform3f) X(UNIFORM4F, Uniform4f) X(UNIFORM4FV, Uniform4fv) X(UNIFORMBLOCKBINDING, UniformBlockBinding) \
    X(UNIFORMMATRIX4FV, UniformMatrix4fv) X(USEPROGRAM, UseProgram)

#define BBFX_GL_DECLARE(type, name) extern PFNGL##type##PROC name;
BBFX_GL_CALLS(BBFX_GL_DECLARE)
#undef BBFX_GL_DECLARE

/// Facultatives : nulles si le pilote ne sait pas rendre un programme assemblé (ShaderCache).
extern PFNGLGETPROGRAMBINARYPROC GetProgramBinary;
extern PFNGLPROGRAMBINARYPROC ProgramBinary;
extern PFNGLPROGRAMPARAMETERIPROC ProgramParameteri;

/// Relève les fonctions du pilote ; sans effet si c'est déjà fait. Un contexte doit être actif.
void load();

/// Le pilote compile les programmes quand on les lui donne, et non dans des fils à lui. Avec le pilote AMD, l'échange
/// d'images qui suivait un programme neuf attendait parfois ces fils sans fin : l'image se figeait. À appeler avant le
/// premier programme ; sans effet si le pilote n'a pas ce réglage.
void compileInPlace();
/// Nombre de fils que le pilote se donne pour compiler ; -1 s'il ne le dit pas.
int compilerThreads();

/// Un programme fait d'un fragment et, d'office, du triangle qui couvre l'image. Les fichiers
/// viennent des ressources ; `#include <nom>` y est compris. Compilé à son premier usage.
class Program {
public:
    explicit Program(std::string fragment, std::string vertex = "screen.vert") : mFragment(std::move(fragment)), mVertex(std::move(vertex)) {}
    ~Program();
    Program(const Program&) = delete;
    Program& operator=(const Program&) = delete;

    /// L'active. Faux si ses fichiers ne se compilent pas ; la raison est écrite une fois au journal.
    bool use();
    Program& set(const char* name, float value);
    Program& set(const char* name, int value);
    Program& set(const char* name, float x, float y);
    Program& set(const char* name, const Ogre::Vector3& value);
    Program& set(const char* name, const Ogre::Vector4& value);
    Program& set(const char* name, const Ogre::Matrix4& value);
    /// Donne à lire une texture ; les unités se remplissent dans l'ordre des appels depuis use().
    Program& read(const char* name, GLuint texture, GLenum kind = GL_TEXTURE_2D);
    void release();

private:
    GLint at(const char* name);

    std::string mFragment, mVertex;
    GLuint mId = 0;
    int mUnit = 0;
    bool mBroken = false;
    std::map<std::string, GLint> mPlaces;
};

/// Une texture à soi, avec ses niveaux.
class Texture {
public:
    Texture() = default;
    ~Texture() { release(); }
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    /// La met à cette taille. Vrai si elle vient d'être (re)faite : son contenu est alors noir, sauf une profondeur.
    bool ensure(int width, int height, GLint format, int levels = 1, GLint filter = GL_LINEAR, GLint wrap = GL_CLAMP_TO_EDGE);
    GLuint id() const { return mId; }
    int width(int level = 0) const { return (mWidth >> level) > 0 ? mWidth >> level : 1; }
    int height(int level = 0) const { return (mHeight >> level) > 0 ? mHeight >> level : 1; }
    int levels() const { return mLevels; }
    void release();

private:
    GLuint mId = 0;
    int mWidth = 0, mHeight = 0, mLevels = 1;
    GLint mFormat = 0;
};

/// Une grande image remise à la carte par bandes de deux mégaoctets, une par image affichée. D'un bloc, seize mégaoctets
/// arrêtent l'affichage soixante millisecondes dès que rien n'a été envoyé depuis quelques secondes : le pilote refait
/// alors sa zone d'envoi à cette taille. Mesuré : un tampon rempli par un autre fil et un second contexte bloquent autant.
class Sending {
public:
    /// Les points restent en place jusqu'à la dernière bande.
    Sending(const void* points, int width, int height, GLenum format, GLenum type, std::size_t pointSize)
        : mPoints(static_cast<const std::uint8_t*>(points)), mWidth(width), mHeight(height), mFormat(format), mType(type), mRow(width * pointSize) {}
    /// Remet la bande suivante à la texture 2D liée, dont la place est faite. Vrai quand tout y est.
    bool step();
    bool isDone() const { return mSent >= mHeight; }

private:
    const std::uint8_t* mPoints;
    int mWidth, mHeight, mSent = 0;
    GLenum mFormat, mType;
    std::size_t mRow;
};

/// Les passes suivantes s'écrivent dans cette texture.
void drawInto(GLuint texture, int width, int height, int level = 0);
inline void drawInto(const Texture& texture, int level = 0) { drawInto(texture.id(), texture.width(level), texture.height(level), level); }
/// Dessine le triangle qui couvre l'image, avec le programme actif.
///
/// Sur un PC chargé, le pilote AMD oublie parfois de rouvrir sa limite de dessin quand une passe est plus grande que celle
/// d'avant : seule la surface de la précédente est écrite, le reste garde ce qu'il portait. La passe suivante est entière.
/// Une passe qui grandit écrit donc sans mélange dans une texture qui n'a que ce rôle : son ancien contenu, presque le même,
/// ne se voit pas. À pas fixe (export), elle est dessinée deux fois : la seconde, de même taille que la première, est entière.
void drawScreen();
/// La taille du dernier dessin fait par OGRE : la passe qui suit grandit-elle ? Appelé par `KeptGlState`.
void drawnBefore(int width, int height);
/// Essais : la n-ième passe qui grandit, à partir de maintenant, sera coupée ainsi. Rend combien de passes ont grandi depuis l'appel d'avant.
int cutGrowingPass(int rank);
/// Prépare un dessin dont le programme de points calcule tout, d'après `gl_VertexID`.
void drawNothing();
/// Numéro OpenGL d'une texture d'OGRE.
GLuint idOf(const Ogre::TexturePtr& texture);
/// Rend tout ce que ce fichier partage. À appeler tant que le contexte existe.
void releaseShared();

} // namespace bbfx::gl
