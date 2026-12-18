#include <nexus.h>

#define CHECK(condition)                                                                                                                             \
  do {                                                                                                                                               \
    if (!(condition)) {                                                                                                                              \
      NexusError *write_error;                                                                                                                       \
                                                                                                                                                     \
      write_error = nexus_stdio_stderr_write_formatted("crypto check failed at line %d\n", __LINE__);                                                \
                                                                                                                                                     \
      return write_error->code == GLOBAL_NEXUS_ERROR_SUCCESS ? 1 : 2;                                                                                \
    }                                                                                                                                                \
  } while (0)

/* SHA/BLAKE2 expected bytes were generated with Python hashlib, independently
   of Nexus. BLAKE3 cases are the upstream 1.8.2 unkeyed test vectors; input is
   the repeating byte sequence 0..250. Only the API's 32-byte output is used. */
static const struct {
  NexusHashAlgorithm algorithm;
  uint32             length;
  const char        *hex;
} n_hash_test_vectors[] = {
    {NHA_SHA256, 0U, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"},
    {NHA_SHA256, 1U, "6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d"},
    {NHA_SHA256, 3U, "ae4b3280e56e2faf83f414a6e3dabe9d5fbe18976544c05fed121accb85b53fc"},
    {NHA_SHA256, 55U, "463eb28e72f82e0a96c0a4cc53690c571281131f672aa229e0d45ae59b598b59"},
    {NHA_SHA256, 56U, "da2ae4d6b36748f2a318f23e7ab1dfdf45acdc9d049bd80e59de82a60895f562"},
    {NHA_SHA256, 63U, "29af2686fd53374a36b0846694cc342177e428d1647515f078784d69cdb9e488"},
    {NHA_SHA256, 64U, "fdeab9acf3710362bd2658cdc9a29e8f9c757fcf9811603a8c447cd1d9151108"},
    {NHA_SHA256, 65U, "4bfd2c8b6f1eec7a2afeb48b934ee4b2694182027e6d0fc075074f2fabb31781"},
    {NHA_SHA256, 111U, "60780e9451bdc43cf4530ffc95cbb0c4eb24dae2c39f55f334d679e076c08065"},
    {NHA_SHA256, 112U, "09373f127d34e61dbbaa8bc4499c87074f2ddb10e1b465f506d7d70a15011979"},
    {NHA_SHA256, 127U, "92ca0fa6651ee2f97b884b7246a562fa71250fedefe5ebf270d31c546bfea976"},
    {NHA_SHA256, 128U, "471fb943aa23c511f6f72f8d1652d9c880cfa392ad80503120547703e56a2be5"},
    {NHA_SHA256, 129U, "5099c6a56203f9687f7d33f4bfdf576d31dc91f6b695ecea38b2770c87631135"},
    {NHA_SHA256, 255U, "857df204175f077a9986709897f00ee0bcc0449585248e4b42498337e9329999"},
    {NHA_SHA256, 1023U, "1c5e88a585b61754df6137d66632a7348557a88358afc401b0a0a4fc427104a9"},
    {NHA_SHA256, 1024U, "2bce1ba628720664be4b9fdd77aae0678e5f0f3f02fc6ff641ec879094f6a404"},
    {NHA_SHA256, 1025U, "bc0b6b10b89b9487a12fda2a8cc13194e7091c217aabf8b92846274026f4bcd0"},
    {NHA_SHA256, 2048U, "b2a8170614e23194ae2951423d601987f518ce2f11205d7b0b708080103b9f76"},
    {NHA_SHA256, 4097U, "a16560d668b843fb3be99ace41dbd18471f342bd3255a1d21204b35e43f74436"},
    {NHA_SHA512, 0U,
     "cf83e1357eefb8bdf1542850d66d8007d620e4050b5715dc83f4a921d36ce9ce47d0d13c5d85f2b0ff8318d2877eec2f63b931bd47417a81a538327af927da3e"},
    {NHA_SHA512, 1U,
     "b8244d028981d693af7b456af8efa4cad63d282e19ff14942c246e50d9351d22704a802a71c3580b6370de4ceb293c324a8423342557d4e5c38438f0e36910ee"},
    {NHA_SHA512, 3U,
     "8081da5f9c1e3d0e1aa16f604d5e5064543cff5d7bace2bb312252461e151b3fe0f034ea8dc1dacff3361a892d625fbe1b614cda265f87a473c24b0fa1d91dfd"},
    {NHA_SHA512, 55U,
     "6856647f269c2ee3d8128f0b25427659d880641ef343300dd3cd4679168f58d6527fda70b4ebc854e2065e172b7d58c1536992c0810599259ba84a2b40c65414"},
    {NHA_SHA512, 56U,
     "8b12b2f6fe400a51d29656e2b8c42a1bbfe6fcf3e425da430db05d1a2dda14790dee20fa8b22d8762afffe4988a5c98a4430d22a17e41e23d90fa61ab75671a9"},
    {NHA_SHA512, 63U,
     "9dc9c5598e55dc42955695320839788e353f1d7f6ba74df74c80a8a52f463c0697f57f68835d1418f4ce9b6530cd79bd0f4c6f7e13c93feb1218c0b65c2c0561"},
    {NHA_SHA512, 64U,
     "ee4320ebaf3fdb4f2c832b137200c08e235e0fa7bbd0eb1740c7063ba8a0d151da77e003398e1714a955d475b05e3e950b639503b452ec185de4229bc4873949"},
    {NHA_SHA512, 65U,
     "02856cef735f9acec6b9e33f0fbc8f9804d2aa54187f382b8ae842e5d3696c07459aad2a5aed25ea5e117eb1c7ba35da6a7a8adce9e6afe3ad79e9fa42d5bba8"},
    {NHA_SHA512, 111U,
     "a1a111449b198d9b1f538bad7f3fc1022b3a5b1a5e90a0bc860de8512746cbc31599e6c834de3a3235327af0b51ff57bf7acf1974a73014d9c3953812edc7c8d"},
    {NHA_SHA512, 112U,
     "c5fbd731d19d2ae1180f001be72c2c1aaba1d7b094b3748880e24593b8e117a750e11c1bd867cc2f96dace8c8b74abd2d5c4f236be444e77d30d1916174070b9"},
    {NHA_SHA512, 127U,
     "eab89674feaa34e27aebeeff3c0a4d70070bb872d5e9f186cf1dbbdee517b6e35724d629ff025a5b07185e911ada7e3c8acf830aa0e4f71777bd2d44f504f7f0"},
    {NHA_SHA512, 128U,
     "1dffd5e3adb71d45d2245939665521ae001a317a03720a45732ba1900ca3b8351fc5c9b4ca513eba6f80bc7b1d1fdad4abd13491cb824d61b08d8c0e1561b3f7"},
    {NHA_SHA512, 129U,
     "1d9da57fbbdab09afb3506ab2d223d06109d65c1c8ad197f50138f714bc4c3f2fe5787922639c680acad1c651f955990425954ce2cba0c5cc83f2667d878eb0f"},
    {NHA_SHA512, 255U,
     "e9746a5516961da1fdc8e6c59350cd147b7d80c120cc7ed621399faeb2462c28f34217a13009a8e6a721f538356db9a9b64d9a5412e0fd07d24cac1315d95548"},
    {NHA_SHA512, 1023U,
     "c260dc7074f5d12c5226aecfdb8e3f9b6457b14d980aa0d28b2082d78377ee8c33d65466d9f369cfb347e86d806ab5a9488dd93b63252341106f3604d8e96879"},
    {NHA_SHA512, 1024U,
     "9af3eed7e9dd11428bb922c6830c32065154532303781f8ea4f20792d616703884d564ebfd2bfa65faed8fc8fd91d9e1d3f12897fbb1e2247632db70ce30573e"},
    {NHA_SHA512, 1025U,
     "1f0cb287c12671e2f498170ff2762886686ceb88b7d63f944708d3060752376ff38e4a88ab7ceb0bb437083e7f1d051049b8d94356e72e4d59adcc102f585ac0"},
    {NHA_SHA512, 2048U,
     "586dec844d81eca239c38078af4e1531b7490aff64b7bc8939c7613b7332653eb142638f5e53c7fa755315bc25dbe97979deb832e586e9c7c5dd9cfb318b8940"},
    {NHA_SHA512, 4097U,
     "792d06a3e2418827f6059cd78dbb16d07bf86bfd3f542e326dac9fe5ed9e5037cdd2ac00be625add28e0e2408aa6118671e9e57872c6b78a327b1692be444078"},
    {NHA_BLAKE2B512, 0U,
     "786a02f742015903c6c6fd852552d272912f4740e15847618a86e217f71f5419d25e1031afee585313896444934eb04b903a685b1448b755d56f701afe9be2ce"},
    {NHA_BLAKE2B512, 1U,
     "2fa3f686df876995167e7c2e5d74c4c7b6e48f8068fe0e44208344d480f7904c36963e44115fe3eb2a3ac8694c28bcb4f5a0f3276f2e79487d8219057a506e4b"},
    {NHA_BLAKE2B512, 3U,
     "40a374727302d9a4769c17b5f409ff32f58aa24ff122d7603e4fda1509e919d4107a52c57570a6d94e50967aea573b11f86f473f537565c66f7039830a85d186"},
    {NHA_BLAKE2B512, 55U,
     "659858f0b5c9edab5b94fd732f6e6b17c51cc096104f09beb3afc3aa467c2ecf885c4c6541effa9023d3b5738ae5a14d867e15db06fe1f9d1127b77e1aabb516"},
    {NHA_BLAKE2B512, 56U,
     "26cca0126f5d1a813c62e5c71001c046f9c92095704550be5873a495a999ad010a4f79491f24f286500adce1a137bc2084e4949f5b7294cefe51ecaff8e95cba"},
    {NHA_BLAKE2B512, 63U,
     "d10bf9a15b1c9fc8d41f89bb140bf0be08d2f3666176d13baac4d381358ad074c9d4748c300520eb026daeaea7c5b158892fde4e8ec17dc998dcd507df26eb63"},
    {NHA_BLAKE2B512, 64U,
     "2fc6e69fa26a89a5ed269092cb9b2a449a4409a7a44011eecad13d7c4b0456602d402fa5844f1a7a758136ce3d5d8d0e8b86921ffff4f692dd95bdc8e5ff0052"},
    {NHA_BLAKE2B512, 65U,
     "fcbe8be7dcb49a32dbdf239459e26308b84dff1ea480df8d104eeff34b46fae98627b450c2267d48c0946a697c5b59531452ac0484f1c84e3a33d0c339bb2e28"},
    {NHA_BLAKE2B512, 111U,
     "bf23c0c25c8060e4f6995f1623a3bebecaa96e308680000a8aa3cd56bb1a6da099e10d9231b37f4519b2efd2c24de72f31a5f19535241b4a59fa3c03ceb790e7"},
    {NHA_BLAKE2B512, 112U,
     "877fd652c05281009c0a5250e7a3a671f8b18c108817fe4a874de22da8e45db11958a600c5f62e67d36cbf84474cf244a9c2b03a9fb9dc711cd1a2cab6f3fae0"},
    {NHA_BLAKE2B512, 127U,
     "b6292669ccd38d5f01caae96ba272c76a879a45743afa0725d83b9ebb26665b731f1848c52f11972b6644f554c064fa90780dbbbf3a89d4fc31f67df3e5857ef"},
    {NHA_BLAKE2B512, 128U,
     "2319e3789c47e2daa5fe807f61bec2a1a6537fa03f19ff32e87eecbfd64b7e0e8ccff439ac333b040f19b0c4ddd11a61e24ac1fe0f10a039806c5dcc0da3d115"},
    {NHA_BLAKE2B512, 129U,
     "f59711d44a031d5f97a9413c065d1e614c417ede998590325f49bad2fd444d3e4418be19aec4e11449ac1a57207898bc57d76a1bcf3566292c20c683a5c4648f"},
    {NHA_BLAKE2B512, 255U,
     "fe2c02da499516b0e9fb2dd70c49eb3629039f632e20a880946fb7bc97a7ab09deb7d48774d7f0648141c9d9ede19ae6e0dbf07863a128cf4b00195f0f179f74"},
    {NHA_BLAKE2B512, 1023U,
     "e55fd611a16696f8295ea5120a151e312e5dfb1488ac74be64118ffe1bc1d539e725ad0440e5213de297ba435d381c66edf88eebf28b8d640e31103842d3be29"},
    {NHA_BLAKE2B512, 1024U,
     "8d1090909017add40e749df2d0ebac43273d6fc816bc4ffaf2a6dfabe4206dea13677d2002399e4a38e700d8083db4af8341ee9b3a5147110b6a963a3894e4e2"},
    {NHA_BLAKE2B512, 1025U,
     "7a9e5283a15d13b995755360fde4c65c2ae1bc0cf33e8db2ce8416e5d10697c73fc4b2622a29b938a1faec43d931b02e71ad8635e071265633643a9d9396ec28"},
    {NHA_BLAKE2B512, 2048U,
     "84ef376f8080d5d19a6914c9b8e8eaf71b3f716f5b4f0da4fdf81b6c465a5656e01b52807011e1fce05e77729aae5422c6424fe241f7ba93da39456e5c5448d9"},
    {NHA_BLAKE2B512, 4097U,
     "a1aca2bd515e5a87ed22476d9209f748754ebaeddef9cd1e1d57c12cc4b9029342cb74899a9f23cfece0ee8be2fd86e9e72a9289921231a6e40883d01694e0dd"},
    {NHA_BLAKE2S256, 0U, "69217a3079908094e11121d042354a7c1f55b6482ca1a51e1b250dfd1ed0eef9"},
    {NHA_BLAKE2S256, 1U, "e34d74dbaf4ff4c6abd871cc220451d2ea2648846c7757fbaac82fe51ad64bea"},
    {NHA_BLAKE2S256, 3U, "e8f91c6ef232a041452ab0e149070cdd7dd1769e75b3a5921be37876c45c9900"},
    {NHA_BLAKE2S256, 55U, "f4495470f226c8c214be08fdfad4bc4a2a9dbea9136a210df0d4b64929e6fc14"},
    {NHA_BLAKE2S256, 56U, "e290dd270b467f34ab1c002d340fa016257ff19e5833fdbbf2cb401c3b2817de"},
    {NHA_BLAKE2S256, 63U, "e57cb79487dd57902432b250733813bd96a84efce59f650fac26e6696aefafc3"},
    {NHA_BLAKE2S256, 64U, "56f34e8b96557e90c1f24b52d0c89d51086acf1b00f634cf1dde9233b8eaaa3e"},
    {NHA_BLAKE2S256, 65U, "1b53ee94aaf34e4b159d48de352c7f0661d0a40edff95a0b1639b4090e974472"},
    {NHA_BLAKE2S256, 111U, "0a4049d57e833b5695fac93dd1fbef3166b44b12ad11248662383ae051e15827"},
    {NHA_BLAKE2S256, 112U, "81dcc0678bb6a765e48c3209654fe90089ce44ff5618477e39ab286476df052b"},
    {NHA_BLAKE2S256, 127U, "f18417b39d617ab1c18fdf91ebd0fc6d5516bb34cf39364037bce81fa04cecb1"},
    {NHA_BLAKE2S256, 128U, "1fa877de67259d19863a2a34bcc6962a2b25fcbf5cbecd7ede8f1fa36688a796"},
    {NHA_BLAKE2S256, 129U, "5bd169e67c82c2c2e98ef7008bdf261f2ddf30b1c00f9e7f275bb3e8a28dc9a2"},
    {NHA_BLAKE2S256, 255U, "d96772649409d6df967e34e7aee3902033b81d7d44f1943e0c0a5f8057f774b8"},
    {NHA_BLAKE2S256, 1023U, "e73d4cf80407e185a3f0d14c0472d35e2ca15218ce76004e8a596065d33af5c3"},
    {NHA_BLAKE2S256, 1024U, "eefe540b091c081f91a31b4db99926352f05cc012a7a1402268923dd00a278d7"},
    {NHA_BLAKE2S256, 1025U, "9b4b1bfb89177545cc59b321be5403774c58f061db927f04d206116b8278d2b4"},
    {NHA_BLAKE2S256, 2048U, "e0edc36d40bfa488e118fb944ad9361e1ec72fe8f24570e4ef64876b7e3d1a49"},
    {NHA_BLAKE2S256, 4097U, "e9c3959a48e4d0c3e58e2c6fc2686955a677f2c315eeb0097f3e2fe543a01ab9"},
#if NEXUS_HASH_ENABLE_BLAKE3
    {NHA_BLAKE3, 0U, "af1349b9f5f9a1a6a0404dea36dcc9499bcb25c9adc112b7cc9a93cae41f3262"},
    {NHA_BLAKE3, 1U, "2d3adedff11b61f14c886e35afa036736dcd87a74d27b5c1510225d0f592e213"},
    {NHA_BLAKE3, 2U, "7b7015bb92cf0b318037702a6cdd81dee41224f734684c2c122cd6359cb1ee63"},
    {NHA_BLAKE3, 3U, "e1be4d7a8ab5560aa4199eea339849ba8e293d55ca0a81006726d184519e647f"},
    {NHA_BLAKE3, 4U, "f30f5ab28fe047904037f77b6da4fea1e27241c5d132638d8bedce9d40494f32"},
    {NHA_BLAKE3, 5U, "b40b44dfd97e7a84a996a91af8b85188c66c126940ba7aad2e7ae6b385402aa2"},
    {NHA_BLAKE3, 6U, "06c4e8ffb6872fad96f9aaca5eee1553eb62aed0ad7198cef42e87f6a616c844"},
    {NHA_BLAKE3, 7U, "3f8770f387faad08faa9d8414e9f449ac68e6ff0417f673f602a646a891419fe"},
    {NHA_BLAKE3, 8U, "2351207d04fc16ade43ccab08600939c7c1fa70a5c0aaca76063d04c3228eaeb"},
    {NHA_BLAKE3, 63U, "e9bc37a594daad83be9470df7f7b3798297c3d834ce80ba85d6e207627b7db7b"},
    {NHA_BLAKE3, 64U, "4eed7141ea4a5cd4b788606bd23f46e212af9cacebacdc7d1f4c6dc7f2511b98"},
    {NHA_BLAKE3, 65U, "de1e5fa0be70df6d2be8fffd0e99ceaa8eb6e8c93a63f2d8d1c30ecb6b263dee"},
    {NHA_BLAKE3, 127U, "d81293fda863f008c09e92fc382a81f5a0b4a1251cba1634016a0f86a6bd640d"},
    {NHA_BLAKE3, 128U, "f17e570564b26578c33bb7f44643f539624b05df1a76c81f30acd548c44b45ef"},
    {NHA_BLAKE3, 129U, "683aaae9f3c5ba37eaaf072aed0f9e30bac0865137bae68b1fde4ca2aebdcb12"},
    {NHA_BLAKE3, 1023U, "10108970eeda3eb932baac1428c7a2163b0e924c9a9e25b35bba72b28f70bd11"},
    {NHA_BLAKE3, 1024U, "42214739f095a406f3fc83deb889744ac00df831c10daa55189b5d121c855af7"},
    {NHA_BLAKE3, 1025U, "d00278ae47eb27b34faecf67b4fe263f82d5412916c1ffd97c8cb7fb814b8444"},
    {NHA_BLAKE3, 2048U, "e776b6028c7cd22a4d0ba182a8bf62205d2ef576467e838ed6f2529b85fba24a"},
    {NHA_BLAKE3, 2049U, "5f4d72f40d7a5f82b15ca2b2e44b1de3c2ef86c426c95c1af0b6879522563030"},
    {NHA_BLAKE3, 3072U, "b98cb0ff3623be03326b373de6b9095218513e64f1ee2edd2525c7ad1e5cffd2"},
    {NHA_BLAKE3, 3073U, "7124b49501012f81cc7f11ca069ec9226cecb8a2c850cfe644e327d22d3e1cd3"},
    {NHA_BLAKE3, 4096U, "015094013f57a5277b59d8475c0501042c0b642e531b0a1c8f58d2163229e969"},
    {NHA_BLAKE3, 4097U, "9b4052b38f1c5fc8b1f9ff7ac7b27cd242487b3d890d15c96a1c25b8aa0fb995"},
    {NHA_BLAKE3, 5120U, "9cadc15fed8b5d854562b26a9536d9707cadeda9b143978f319ab34230535833"},
    {NHA_BLAKE3, 5121U, "628bd2cb2004694adaab7bbd778a25df25c47b9d4155a55f8fbd79f2fe154cff"},
    {NHA_BLAKE3, 6144U, "3e2e5b74e048f3add6d21faab3f83aa44d3b2278afb83b80b3c35164ebeca205"},
    {NHA_BLAKE3, 6145U, "f1323a8631446cc50536a9f705ee5cb619424d46887f3c376c695b70e0f0507f"},
    {NHA_BLAKE3, 7168U, "61da957ec2499a95d6b8023e2b0e604ec7f6b50e80a9678b89d2628e99ada77a"},
    {NHA_BLAKE3, 7169U, "a003fc7a51754a9b3c7fae0367ab3d782dccf28855a03d435f8cfe74605e7817"},
    {NHA_BLAKE3, 8192U, "aae792484c8efe4f19e2ca7d371d8c467ffb10748d8a5a1ae579948f718a2a63"},
    {NHA_BLAKE3, 8193U, "bab6c09cb8ce8cf459261398d2e7aef35700bf488116ceb94a36d0f5f1b7bc3b"},
    {NHA_BLAKE3, 16384U, "f875d6646de28985646f34ee13be9a576fd515f76b5b0a26bb324735041ddde4"},
    {NHA_BLAKE3, 31744U, "62b6960e1a44bcc1eb1a611a8d6235b6b4b78f32e7abc4fb4c6cdcce94895c47"},
    {NHA_BLAKE3, 102400U, "bc3e3d41a1146b069abffad3c0d44860cf664390afce4d9661f7902e7943e085"},
#endif
};

static boolean n_hash_test_hex_matches(const byte *digest, uint_large size, const char *hex) {
  static const char digits[] = "0123456789abcdef";
  uint_large        index;

  for (index = 0; index < size; ++index) {
    if (hex[index * 2U] != digits[digest[index] >> 4U] || hex[(index * 2U) + 1U] != digits[digest[index] & 15U]) {
      return FALSE;
    }
  }

  return hex[size * 2U] == '\0';
}

static int n_hash_test_digests(void) {
  static const uint32 chunks[] = {1U, 7U, 63U, 64U, 65U, 127U, 128U, 1023U, 1024U};
  byte                input[102401];
  byte                digest[NEXUS_HASH_DIGEST_SIZE_MAX + 2U];
  NexusHashContext   *context;
  NexusHashContext   *other;
  NexusHashAlgorithm  algorithm;
  NexusError         *error;
  uint32              index;
  uint32              vector;
  uint32              size;
  uint32              offset;
  uint32              count;
  uint32              chunk;

  /* Offset by one so every nonempty input also exercises unaligned bytes. */
  for (index = 1; index < NEXUS_SIZEOF(input); ++index) {
    input[index] = (byte)((index - 1U) % 251U);
  }

  for (vector = 0; vector < NEXUS_SIZEOF(n_hash_test_vectors) / NEXUS_SIZEOF(n_hash_test_vectors[0]); ++vector) {
    algorithm = n_hash_test_vectors[vector].algorithm;
    count     = n_hash_test_vectors[vector].length;
    size      = nexus_hash_digest_size_get(algorithm);
    CHECK(count < NEXUS_SIZEOF(input));
    nexus_memory_bytes_set(digest, NEXUS_SIZEOF(digest), 0xA5);
    error = nexus_hash_digest(algorithm, count == 0 ? NULL : input + 1, count, digest + 1, size);
    CHECK(error->code == GLOBAL_NEXUS_ERROR_SUCCESS);
    CHECK(digest[0] == 0xA5 && digest[size + 1U] == 0xA5);
    CHECK(n_hash_test_hex_matches(digest + 1, size, n_hash_test_vectors[vector].hex));

    for (chunk = 0; chunk < NEXUS_SIZEOF(chunks) / NEXUS_SIZEOF(chunks[0]); ++chunk) {
      CHECK(nexus_hash_context_create(algorithm, &context)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
      CHECK(nexus_hash_context_update(context, NULL, 0)->code == GLOBAL_NEXUS_ERROR_SUCCESS);

      for (offset = 0; offset < count; offset += index) {
        index = count - offset;

        if (index > chunks[chunk]) {
          index = chunks[chunk];
        }

        CHECK(nexus_hash_context_update(context, input + 1U + offset, index)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
      }

      CHECK(nexus_hash_context_finalize(context, digest + 1, size)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
      nexus_hash_context_destroy(context);
      CHECK(n_hash_test_hex_matches(digest + 1, size, n_hash_test_vectors[vector].hex));
      CHECK(digest[0] == 0xA5 && digest[size + 1U] == 0xA5);
    }
  }

  /* Named entry points have the same canonical output as the generic API. */
  for (algorithm = NHA_SHA256; algorithm < NHA_COUNT; ++algorithm) {
#if !NEXUS_HASH_ENABLE_BLAKE3
    if (algorithm == NHA_BLAKE3) {
      continue;
    }
#endif

    CHECK(nexus_hash_digest(algorithm, "abc", 3U, digest, NEXUS_SIZEOF(digest))->code == GLOBAL_NEXUS_ERROR_SUCCESS);

    switch (algorithm) {
    case NHA_SHA256:
      error = nexus_hash_sha256("abc", 3U, input);
      break;
    case NHA_SHA512:
      error = nexus_hash_sha512("abc", 3U, input);
      break;
    case NHA_BLAKE2B512:
      error = nexus_hash_blake2b512("abc", 3U, input);
      break;
    case NHA_BLAKE2S256:
      error = nexus_hash_blake2s256("abc", 3U, input);
      break;
    case NHA_BLAKE3:
      error = nexus_hash_blake3("abc", 3U, input);
      break;
    default:
      return 1;
    }

    CHECK(error->code == GLOBAL_NEXUS_ERROR_SUCCESS);
    CHECK(nexus_hash_equal_constant_time(digest, input, nexus_hash_digest_size_get(algorithm)));
  }

  CHECK(nexus_hash_context_create(NHA_SHA256, &context)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(nexus_hash_context_create(NHA_SHA512, &other)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(nexus_hash_context_update(context, "a", 1U)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(nexus_hash_context_update(other, "abc", 3U)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(nexus_hash_context_update(context, "bc", 2U)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(nexus_hash_context_finalize(other, digest, NEXUS_SIZEOF(digest))->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(nexus_hash_sha512("abc", 3U, input)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(nexus_hash_equal_constant_time(digest, input, NEXUS_HASH_SHA512_SIZE));
  CHECK(nexus_hash_context_finalize(context, digest, NEXUS_SIZEOF(digest))->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(nexus_hash_sha256("abc", 3U, input)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(nexus_hash_equal_constant_time(digest, input, NEXUS_HASH_SHA256_SIZE));
  nexus_hash_context_destroy(context);
  nexus_hash_context_destroy(other);

#if NEXUS_ARCHITECTURE_IS_64_BIT
  /* Cumulative overflow is rejected before touching the supplied input. */
  CHECK(nexus_hash_context_create(NHA_SHA256, &context)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(nexus_hash_context_update(context, "a", 1U)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(nexus_hash_context_update(context, input, (uint_large)(UINT64_MAX_VAL / 8U))->code == GLOBAL_NEXUS_HASH_ERROR_INPUT_TOO_LARGE);
  nexus_hash_context_destroy(context);
#endif
  CHECK(nexus_hash_context_create(NHA_SHA512, &context)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  nexus_hash_context_destroy(context);
  nexus_memory_bytes_set(digest, NEXUS_SIZEOF(digest), 0xA5);
#if NEXUS_ARCHITECTURE_IS_64_BIT
  CHECK(nexus_hash_sha256(input, (uint_large)((UINT64_MAX_VAL / 8U) + 1U), digest)->code == GLOBAL_NEXUS_HASH_ERROR_INPUT_TOO_LARGE);
#endif

  for (index = 0; index < NEXUS_SIZEOF(digest); ++index) {
    CHECK(digest[index] == 0xA5);
  }

#if !NEXUS_HASH_ENABLE_BLAKE3
  context = NULL;
  CHECK(nexus_hash_digest_size_get(NHA_BLAKE3) == NEXUS_HASH_BLAKE3_SIZE);
  CHECK(nexus_hash_context_create(NHA_BLAKE3, &context)->code == GLOBAL_NEXUS_HASH_ERROR_UNSUPPORTED);
  CHECK(context == NULL);
  CHECK(nexus_hash_blake3(NULL, 0, digest)->code == GLOBAL_NEXUS_HASH_ERROR_UNSUPPORTED);
  CHECK(digest[0] == 0xA5);
#endif

  return 0;
}

static int n_hash_test_hmac(void) {
  byte   key[131];
  byte   tag[NEXUS_HASH_DIGEST_SIZE_MAX + 2U];
  uint32 index;

  nexus_memory_bytes_set(key, NEXUS_SIZEOF(key), 0x0B);
  nexus_memory_bytes_set(tag, NEXUS_SIZEOF(tag), 0xA5);
  CHECK(nexus_hash_hmac_sha256(key, 20U, "Hi There", 8U, tag + 1)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(n_hash_test_hex_matches(tag + 1, 32U, "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7"));
  CHECK(tag[0] == 0xA5 && tag[33U] == 0xA5);
  nexus_memory_bytes_set(tag, NEXUS_SIZEOF(tag), 0xA5);
  CHECK(nexus_hash_hmac_sha512(key, 20U, "Hi There", 8U, tag + 1)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(n_hash_test_hex_matches(
      tag + 1, 64U,
      "87aa7cdea5ef619d4ff0b4241a1d6cb02379f4e2ce4ec2787ad0b30545e17cdedaa833b7d6b8a702038b274eaea3f4e4be9d914eeb61f1702e696c203a126854"));
  CHECK(tag[0] == 0xA5 && tag[65U] == 0xA5);
  nexus_memory_bytes_set(tag, NEXUS_SIZEOF(tag), 0xA5);
  nexus_memory_bytes_set(key, NEXUS_SIZEOF(key), 0xAA);
  CHECK(nexus_hash_hmac_sha256(key, 131U,
                               "Test Using Larger Than Block-"
                               "Size Key - Hash Key First",
                               54U, tag + 1)
            ->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(n_hash_test_hex_matches(tag + 1, 32U, "60e431591ee0b67f0d8a26aacbf5b77f8e0bc6213728c5140546040f0ee37f54"));
  CHECK(tag[0] == 0xA5 && tag[33U] == 0xA5);
  nexus_memory_bytes_set(tag, NEXUS_SIZEOF(tag), 0xA5);
  CHECK(nexus_hash_hmac_sha512(key, 131U,
                               "Test Using Larger Than Block-"
                               "Size Key - Hash Key First",
                               54U, tag + 1)
            ->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(n_hash_test_hex_matches(
      tag + 1, 64U,
      "80b24263c7c1a3ebb71493c1dd7be8b49b46d1f41b4aeec1121b013783f8f3526b56d037e05f2598bd0fd2215d6a1e5295e64f73f63f0aec8b915a985d786598"));
  CHECK(tag[0] == 0xA5 && tag[65U] == 0xA5);
  nexus_memory_bytes_set(tag, NEXUS_SIZEOF(tag), 0xA5);
  CHECK(nexus_hash_hmac_sha256(NULL, 0U, NULL, 0U, tag + 1)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(n_hash_test_hex_matches(tag + 1, 32U, "b613679a0814d9ec772f95d778c35fc5ff1697c493715653c6c712144292c5ad"));
  CHECK(tag[0] == 0xA5 && tag[33U] == 0xA5);
  nexus_memory_bytes_set(tag, NEXUS_SIZEOF(tag), 0xA5);
  CHECK(nexus_hash_hmac_sha512(NULL, 0U, NULL, 0U, tag + 1)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(n_hash_test_hex_matches(
      tag + 1, 64U,
      "b936cee86c9f87aa5d3c6f2e84cb5a4239a5fe50480a6ec66b70ab5b1f4ac6730c6c515421b327ec1d69402e53dfb49ad7381eb067b338fd7b0cb22247225d47"));
  CHECK(tag[0] == 0xA5 && tag[65U] == 0xA5);
  nexus_memory_bytes_set(tag, NEXUS_SIZEOF(tag), 0xA5);
  CHECK(nexus_hash_hmac_sha256(key, 131U, "\000\001\000\377", 4U, tag + 1)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(n_hash_test_hex_matches(tag + 1, 32U, "7e25e85cc6c44ec2ce43e759abcc1cdc3e13aed6b5073826e2a7e9136524f771"));
  CHECK(tag[0] == 0xA5 && tag[33U] == 0xA5);
  nexus_memory_bytes_set(tag, NEXUS_SIZEOF(tag), 0xA5);
  CHECK(nexus_hash_hmac_sha512(key, 131U, "\000\001\000\377", 4U, tag + 1)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(n_hash_test_hex_matches(
      tag + 1, 64U,
      "227a8b55a985ce529b8402209b9e4ed61ca17fd89b37d18033bbdb3845e83ee9cbf1820773055e46db0661606733453f9882d2a383d3b10aef4c9e8a291c76ea"));
  CHECK(tag[0] == 0xA5 && tag[65U] == 0xA5);
  nexus_memory_bytes_set(tag, NEXUS_SIZEOF(tag), 0xA5);

#if NEXUS_ARCHITECTURE_IS_64_BIT
  CHECK(nexus_hash_hmac_sha256(key, (uint_large)((UINT64_MAX_VAL / 8U) + 1U), NULL, 0, tag)->code == GLOBAL_NEXUS_HASH_ERROR_INPUT_TOO_LARGE);
  CHECK(nexus_hash_hmac_sha512(NULL, 0, key, (uint_large)(UINT64_MAX_VAL / 8U), tag)->code == GLOBAL_NEXUS_HASH_ERROR_INPUT_TOO_LARGE);
#endif

  for (index = 0; index < NEXUS_SIZEOF(tag); ++index) {
    CHECK(tag[index] == 0xA5);
  }

  CHECK(nexus_hash_equal_constant_time(NULL, NULL, 0));
  CHECK(nexus_hash_equal_constant_time(tag, tag, NEXUS_SIZEOF(tag)));

  nexus_memory_bytes_copy_untraced(tag, key, NEXUS_SIZEOF(tag));

  for (index = 0; index < NEXUS_SIZEOF(tag); ++index) {
    key[index] ^= 1U;
    CHECK(!nexus_hash_equal_constant_time(tag, key, NEXUS_SIZEOF(tag)));
    key[index] ^= 1U;
  }

  return 0;
}

static int n_hash_test_argon2id(void) {
  NexusHashArgon2idConfiguration configuration;
  byte                           salt[NEXUS_HASH_ARGON2ID_SALT_SIZE];
  byte                           password[32];
  byte                           digest[NEXUS_HASH_ARGON2ID_SIZE + 2U];
  boolean                        matches;
  uint32                         index;

  configuration = nexus_hash_argon2id_configuration_default();
  CHECK(configuration.memory_kib == 65536U && configuration.iterations == 3U && configuration.parallelism == 4U);
  CHECK(NEXUS_HASH_ARGON2ID_VERSION == 0x13U);
  nexus_memory_bytes_set(password, NEXUS_SIZEOF(password), 1);
  nexus_memory_bytes_set(salt, NEXUS_SIZEOF(salt), 2);
  nexus_memory_bytes_set(digest, NEXUS_SIZEOF(digest), 0xA5);
  configuration.memory_kib  = 32U;
  configuration.iterations  = 3U;
  configuration.parallelism = 4U;
#if NEXUS_HASH_ENABLE_ARGON2ID
  /* Expected results from OpenSSL 3.5's independent Argon2id KDF, v=19. */
  configuration.memory_kib  = 32U;
  configuration.iterations  = 3U;
  configuration.parallelism = 4U;
  CHECK(nexus_hash_argon2id(password, 32U, salt, &configuration, digest + 1)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(n_hash_test_hex_matches(digest + 1, NEXUS_HASH_ARGON2ID_SIZE, "03aab965c12001c9d7d0d2de33192c0494b684bb148196d73c1df1acaf6d0c2e"));
  CHECK(digest[0] == 0xA5 && digest[NEXUS_HASH_ARGON2ID_SIZE + 1U] == 0xA5);
  matches = FALSE;
  CHECK(nexus_hash_argon2id_verify(password, 32U, salt, &configuration, digest + 1, &matches)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(matches);
  CHECK(nexus_hash_argon2id_verify("wrong", 5U, salt, &configuration, digest + 1, &matches)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(!matches);
  configuration.memory_kib  = 35U;
  configuration.iterations  = 2U;
  configuration.parallelism = 2U;
  CHECK(nexus_hash_argon2id(password, 32U, salt, &configuration, digest + 1)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(n_hash_test_hex_matches(digest + 1, NEXUS_HASH_ARGON2ID_SIZE, "a2c1ce759523f9191c971a16c6cea331bdac0b5854981188de55b665df9ce03a"));
  CHECK(digest[0] == 0xA5 && digest[NEXUS_HASH_ARGON2ID_SIZE + 1U] == 0xA5);
  matches = FALSE;
  CHECK(nexus_hash_argon2id_verify(password, 32U, salt, &configuration, digest + 1, &matches)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(matches);
  CHECK(nexus_hash_argon2id_verify("wrong", 5U, salt, &configuration, digest + 1, &matches)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(!matches);
  configuration.memory_kib  = 8U;
  configuration.iterations  = 1U;
  configuration.parallelism = 1U;
  CHECK(nexus_hash_argon2id(NULL, 0U, salt, &configuration, digest + 1)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(n_hash_test_hex_matches(digest + 1, NEXUS_HASH_ARGON2ID_SIZE, "32b1329ca740d3f43ae5c47432e53c82dc8d0741c1f51f677051601fcb719f50"));
  CHECK(digest[0] == 0xA5 && digest[NEXUS_HASH_ARGON2ID_SIZE + 1U] == 0xA5);
  matches = FALSE;
  CHECK(nexus_hash_argon2id_verify(NULL, 0U, salt, &configuration, digest + 1, &matches)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(matches);
  CHECK(nexus_hash_argon2id_verify("wrong", 5U, salt, &configuration, digest + 1, &matches)->code == GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(!matches);
#else
  CHECK(nexus_hash_argon2id(password, NEXUS_SIZEOF(password), salt, &configuration, digest + 1)->code == GLOBAL_NEXUS_HASH_ERROR_UNSUPPORTED);
  matches = TRUE;
  CHECK(nexus_hash_argon2id_verify(password, NEXUS_SIZEOF(password), salt, &configuration, digest + 1, &matches)->code ==
        GLOBAL_NEXUS_HASH_ERROR_UNSUPPORTED);
  CHECK(!matches);
#endif

  nexus_memory_bytes_set(digest, NEXUS_SIZEOF(digest), 0xA5);
  configuration.iterations = 0;
  matches                  = TRUE;
  CHECK(nexus_hash_argon2id_verify(password, NEXUS_SIZEOF(password), salt, &configuration, digest + 1, &matches)->code ==
        GLOBAL_NEXUS_HASH_ERROR_PARAMETERS_INVALID);
  CHECK(!matches);
  configuration.iterations  = 1U;
  configuration.parallelism = 0;
  CHECK(nexus_hash_argon2id(password, NEXUS_SIZEOF(password), salt, &configuration, digest + 1)->code == GLOBAL_NEXUS_HASH_ERROR_PARAMETERS_INVALID);
  configuration.parallelism = 0x1000000U;
  CHECK(nexus_hash_argon2id(password, NEXUS_SIZEOF(password), salt, &configuration, digest + 1)->code == GLOBAL_NEXUS_HASH_ERROR_PARAMETERS_INVALID);
  configuration.parallelism = 4U;
  configuration.memory_kib  = 31U;
  CHECK(nexus_hash_argon2id(password, NEXUS_SIZEOF(password), salt, &configuration, digest + 1)->code == GLOBAL_NEXUS_HASH_ERROR_PARAMETERS_INVALID);
#if NEXUS_ARCHITECTURE_IS_64_BIT
  CHECK(nexus_hash_argon2id(password, (uint_large)UINT32_MAX_VAL + 1U, salt, &configuration, digest + 1)->code ==
        GLOBAL_NEXUS_HASH_ERROR_INPUT_TOO_LARGE);
#endif

  for (index = 0; index < NEXUS_SIZEOF(digest); ++index) {
    CHECK(digest[index] == 0xA5);
  }

  return 0;
}

int main(void) {
  CHECK(n_hash_test_digests() == 0);
  CHECK(n_hash_test_hmac() == 0);
  CHECK(n_hash_test_argon2id() == 0);

  return 0;
}
